#include "TerminalImpl.hpp"

using namespace cli2;
using namespace cli2::internal;

TerminalImpl::TerminalImpl(OutputStream& out) 
    : out(out)
    , err(out)
{
    cwd = "/";
    lineEditor.setOutput(out);
    lineEditor.setHistory(history);
    lineEditor.setCompleter(&TerminalImpl::doComplete, this);
}

TerminalImpl::TerminalImpl(OutputStream& out, OutputStream& err) 
    : out(out), err(err)
{
    cwd = "/";
    lineEditor.setOutput(out);
    lineEditor.setHistory(history);
    lineEditor.setCompleter(&TerminalImpl::doComplete, this);
}

// ------------------------------------------------------------------ configuration

void TerminalImpl::setFilesystem(cli2::filesystem::System& fs) 
{
    this->fs = &fs;
}

bool TerminalImpl::addProgram(Program& prog) 
{
    if (programs.full()) 
        return false;

    programs.push_back(&prog);
    return true;
}

// ------------------------------------------------------------------ Terminal interface

void TerminalImpl::processChar(char c) 
{
    ansiParser.feed(c);

    while (ansiParser.hasKey())
    {
        Key key = ansiParser.getKey();

        if (rawKeyFunction)
        {
            rawKeyFunction(rawKeyContext, key);
            continue;
        }

        lineEditor.handleKey(key);

        if (lineEditor.isComplete())
        {
            if (not lineEditor.wasAborted())
                executeLine(lineEditor.getLine());

            lineEditor.reset();
            if (not rawKeyFunction)   // program may have activated raw mode during execution
                showPrompt();
        }
    }
}

void TerminalImpl::setPrompt(etl::string_view p) 
{
    prompt = p;
}

void TerminalImpl::start() 
{
    showPrompt();
}

// ------------------------------------------------------------------ prompt

void TerminalImpl::showPrompt() 
{
    out.write(etl::string_view(prompt.c_str(), prompt.size()));
}

// ------------------------------------------------------------------ printLog

void TerminalImpl::printLog(etl::string_view message)
{
    if (rawKeyFunction)
    {
        // Terminal is in raw-key mode (e.g. inside ed/hexed).
        // Just print the message on a new line without disturbing the editor.
        out.newline();
        out.write(message);
        out.newline();
        return;
    }

    // 1. Erase the current prompt + partial-input line.
    out.write("\r\x1b[K");

    // 2. Print the log message.
    out.write(message);
    out.newline();

    // 3. Restore the prompt.
    showPrompt();

    // 4. Restore whatever the user had already typed.
    lineEditor.reprintCurrentLine();
}

// ------------------------------------------------------------------ line execution

void TerminalImpl::executeLine(const char* line) 
{
    if (not line or *line == '\0') 
        return;

    while (*line == ' ' or *line == '\t') 
        ++line;

    if (*line == '\0') 
        return;

    // ---- Built-in: cd ----
    if (::strncmp(line, "cd", 2) == 0 and
        (line[2] == ' ' or line[2] == '\t' or line[2] == '\0'))
    {
        const char* arg = line + 2;
        while (*arg == ' ' or *arg == '\t') 
            ++arg;

        doBuiltinCd(*arg ? arg : "/");
        return;
    }

    // ---- Built-in: exit / quit ----
    if (::strcmp(line, "exit") == 0 or ::strcmp(line, "quit") == 0)
    {
        out.write("Goodbye.");
        out.newline();
        return;
    }

    Pipeline pipeline = CommandParser::parse(line);

    if (not pipeline.empty()) 
        executePipeline(pipeline); 
}

// ------------------------------------------------------------------ pipeline execution

void TerminalImpl::executePipeline(Pipeline& pipeline) 
{
    const auto n = pipeline.stages.size();

    for (auto& pipeBuffer : pipes)  
        pipeBuffer.reset();

    filesystem::File* redirectFile = nullptr;
    OutputFileStream* redirectStream = nullptr;

    alignas(OutputFileStream) char ofsStorage[sizeof(OutputFileStream)];

    if (pipeline.redirect.active() and fs)
    {
        using Flags = filesystem::File::Flags;
        unsigned flags = Flags::WRITE_ONLY | Flags::CREATE;

        if (pipeline.redirect.mode == Redirect::Mode::APPEND)
            flags |= Flags::APPEND;
        else
            flags |= Flags::TRUNCATE;

        Path resolvedPath;
        PathUtils::resolve(cwd, pipeline.redirect.path.c_str(), resolvedPath);

        redirectFile = fs->createFileHandle(resolvedPath);

        if (redirectFile and redirectFile->open(flags))
        {
            redirectStream = new (ofsStorage) OutputFileStream(*redirectFile);
        }
        else
        {
            err.write("Error: cannot open '");
            err.write(resolvedPath);
            err.write("' for writing");
            err.newline();
            return;
        }
    }

    for (size_t i = 0; i < n; ++i)
    {
        auto& stage = pipeline.stages[i];
        const bool isLast = (i == n - 1);

        InputStream* stageIn = (i == 0) ? 
                        nullptr :
                        static_cast<InputStream*>(&pipes[i - 1]);

        OutputStream* stageOut = nullptr;
        if (isLast)
        {
            stageOut = redirectStream ? 
                        static_cast<OutputStream*>(redirectStream) :
                        &out;
        }
        else
            stageOut = &pipes[i];

        runStage(stage, stageIn, *stageOut);
    }

    if (redirectFile)
    {
        redirectFile->sync();
        redirectFile->close();

        if (redirectStream)
            redirectStream->~OutputFileStream();
    }
}

void TerminalImpl::runStage(Stage&        stage,
                            InputStream*  stageIn,
                            OutputStream& stageOut) 
{
    Program* program = findProgram(stage.name());
    if (not program)
    {
        err.write(stage.name());
        err.write(": command not found");
        err.newline();
        return;
    }

    etl::optional<etl::reference_wrapper<InputStream>> optIn;
    if (stageIn) 
        optIn = etl::reference_wrapper<InputStream>(*stageIn);

    etl::optional<etl::reference_wrapper<filesystem::System>> optFs;
    if (fs) 
        optFs = etl::reference_wrapper<filesystem::System>(*fs);

    ProgramContext ctx{optIn, stageOut, err, optFs, cwd};
    program->run(stage.args, ctx);
}

// ------------------------------------------------------------------ program lookup

Program* TerminalImpl::findProgram(const char* name) const 
{
    for (auto* program : programs)
    {
        if (program->getName() == etl::string_view(name))
            return program;
    }

    return nullptr;
}

// ------------------------------------------------------------------ built-in cd

void TerminalImpl::doBuiltinCd(etl::string_view path) 
{
    Path resolved;
    PathUtils::resolve(cwd, path, resolved);

    if (fs)
    {
        auto info = fs->getInfo(resolved);
        if (not info.has_value())
        {
            err.write("cd: ");
            err.write(resolved);
            err.write(": No such file or directory");
            err.newline();
            return;
        }
        if (info->type != filesystem::Info::Type::DIRECTORY)
        {
            err.write("cd: ");
            err.write(resolved);
            err.write(": Not a directory");
            err.newline();
            return;
        }
    }

    cwd = resolved;
}

// ------------------------------------------------------------------ tab completion

bool TerminalImpl::doComplete(void* ctx,
                                etl::string_view prefix,
                                etl::istring& out) 
{
    auto& self = *static_cast<TerminalImpl*>(ctx);

    // Candidates: registered programs + built-in commands
    static constexpr etl::string_view builtins[] = { "cd", "exit", "quit" };

    // Collect all names that start with prefix
    // Use a temporary small fixed array to avoid heap
    static constexpr size_t MAX_CAND = Configuration::MAX_PROGRAMS + 3;
    etl::string_view candidates[MAX_CAND];
    size_t count = 0;

    auto tryAdd = [&](etl::string_view name)
    {
        if (count >= MAX_CAND) 
            return;

        if (name.size() >= prefix.size() and
            etl::string_view(name.data(), prefix.size()) == prefix)
            candidates[count++] = name;
    };

    for (const auto& builtIn : builtins) 
        tryAdd(builtIn);

    for (const auto* program : self.programs)
    {
        if (program) 
            tryAdd(program->getName());
    }

    if (count == 0) 
        return false;

    if (count == 1)
    {
        // Unique match — return the full name
        out.assign(candidates[0].data(), candidates[0].size());
        return true;
    }

    // Multiple matches — find the longest common prefix
    etl::string_view first = candidates[0];
    size_t commonLength = first.size();

    for (size_t i = 1; i < count; ++i)
    {
        size_t lim = etl::min(commonLength, candidates[i].size());
        size_t prefixSize = prefix.size();
        while (prefixSize < lim && first[prefixSize] == candidates[i][prefixSize]) ++prefixSize;
        commonLength = prefixSize;
    }

    if (commonLength <= prefix.size()) 
        return false; // nothing to add

    out.assign(first.data(), commonLength);
    return true;
}