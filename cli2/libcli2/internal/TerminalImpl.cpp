/**
 * @file TerminalImpl.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/internal/TerminalImpl.hpp>
#include <cstring>

namespace cli2::internal
{
    // ------------------------------------------------------------------ construction

    TerminalImpl::TerminalImpl(OutputStream& out) noexcept
        : out_(out), err_(out)
    {
        cwd_ = "/";
        lineEditor_.setOutput(out_);
        lineEditor_.setHistory(history_);
    }

    TerminalImpl::TerminalImpl(OutputStream& out, OutputStream& err) noexcept
        : out_(out), err_(err)
    {
        cwd_ = "/";
        lineEditor_.setOutput(out_);
        lineEditor_.setHistory(history_);
    }

    // ------------------------------------------------------------------ configuration

    void TerminalImpl::setFilesystem(libcli2::filesystem::System& fs) noexcept
    {
        fs_ = &fs;
    }

    bool TerminalImpl::addProgram(Program& prog) noexcept
    {
        if (programs_.full()) return false;
        programs_.push_back(&prog);
        return true;
    }

    // ------------------------------------------------------------------ Terminal interface

    void TerminalImpl::processChar(char c) noexcept
    {
        ansiParser_.feed(c);
        while (ansiParser_.hasKey())
        {
            lineEditor_.handleKey(ansiParser_.getKey());
            if (lineEditor_.isComplete())
            {
                if (!lineEditor_.wasAborted())
                    executeLine(lineEditor_.getLine());
                lineEditor_.reset();
                showPrompt();
            }
        }
    }

    void TerminalImpl::setPrompt(etl::string_view p) noexcept
    {
        prompt_ = p;
    }

    void TerminalImpl::start() noexcept
    {
        showPrompt();
    }

    // ------------------------------------------------------------------ prompt

    void TerminalImpl::showPrompt() noexcept
    {
        out_.write(etl::string_view(prompt_.c_str(), prompt_.size()));
    }

    // ------------------------------------------------------------------ line execution

    void TerminalImpl::executeLine(const char* line) noexcept
    {
        if (!line || *line == '\0') return;

        while (*line == ' ' || *line == '\t') ++line;
        if (*line == '\0') return;

        // ---- Built-in: cd ----
        if (::strncmp(line, "cd", 2) == 0 &&
            (line[2] == ' ' || line[2] == '\t' || line[2] == '\0'))
        {
            const char* arg = line + 2;
            while (*arg == ' ' || *arg == '\t') ++arg;
            doBuiltinCd(*arg ? arg : "/");
            return;
        }

        // ---- Built-in: exit / quit ----
        if (::strcmp(line, "exit") == 0 || ::strcmp(line, "quit") == 0)
        {
            out_.write("Goodbye.\r\n");
            return;
        }

        Pipeline pl = CommandParser::parse(line);
        if (pl.empty()) return;
        executePipeline(pl);
    }

    // ------------------------------------------------------------------ pipeline execution

    void TerminalImpl::executePipeline(Pipeline& pl) noexcept
    {
        const size_t n = pl.stages.size();

        for (auto& pb : pipes_) pb.reset();

        libcli2::filesystem::File* redirectFile = nullptr;
        OutputFileStream* redirectStream        = nullptr;

        alignas(OutputFileStream) char ofsStorage[sizeof(OutputFileStream)];

        if (pl.redirect.active() && fs_)
        {
            using Flags = libcli2::filesystem::File::Flags;
            unsigned flags = Flags::WRITE_ONLY | Flags::CREATE;
            if (pl.redirect.mode == RedirectMode::APPEND)
                flags |= Flags::APPEND;
            else
                flags |= Flags::TRUNCATE;

            redirectFile = fs_->createFileHandle(pl.redirect.path.c_str());
            if (redirectFile && redirectFile->open(flags))
            {
                redirectStream = new (ofsStorage) OutputFileStream(*redirectFile);
            }
            else
            {
                err_.write("Error: cannot open '");
                err_.write(pl.redirect.path.c_str());
                err_.write("' for writing\r\n");
                return;
            }
        }

        for (size_t i = 0; i < n; ++i)
        {
            Stage& stage = pl.stages[i];
            const bool isLast = (i == n - 1);

            InputStream* stageIn =
                (i == 0) ? nullptr
                         : static_cast<InputStream*>(&pipes_[i - 1]);

            OutputStream* stageOut = nullptr;
            if (isLast)
                stageOut = redirectStream ? static_cast<OutputStream*>(redirectStream)
                                         : &out_;
            else
                stageOut = &pipes_[i];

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
                                OutputStream& stageOut) noexcept
    {
        Program* prog = findProgram(stage.name());
        if (!prog)
        {
            err_.write(stage.name());
            err_.write(": command not found\r\n");
            return;
        }

        etl::optional<etl::reference_wrapper<InputStream>> optIn;
        if (stageIn) optIn = etl::reference_wrapper<InputStream>(*stageIn);

        etl::optional<etl::reference_wrapper<libcli2::filesystem::System>> optFs;
        if (fs_) optFs = etl::reference_wrapper<libcli2::filesystem::System>(*fs_);

        ProgramContext ctx{optIn, stageOut, err_, optFs, cwd_};
        prog->run(stage.args, ctx);
    }

    // ------------------------------------------------------------------ program lookup

    Program* TerminalImpl::findProgram(const char* name) const noexcept
    {
        for (auto* p : programs_)
            if (p->getName() == etl::string_view(name))
                return p;
        return nullptr;
    }

    // ------------------------------------------------------------------ built-in cd

    void TerminalImpl::doBuiltinCd(etl::string_view path) noexcept
    {
        etl::string<Configuration::MAX_PATH_LENGTH> resolved;
        PathUtils::resolve(cwd_, path, resolved);

        if (fs_)
        {
            auto info = fs_->getInfo(resolved);
            if (!info.has_value())
            {
                err_.write("cd: ");
                err_.write(resolved);
                err_.write(": No such file or directory\r\n");
                return;
            }
            if (info->type != libcli2::filesystem::Info::Type::DIRECTORY)
            {
                err_.write("cd: ");
                err_.write(resolved);
                err_.write(": Not a directory\r\n");
                return;
            }
        }

        cwd_ = resolved;
    }

} // namespace cli2::internal
