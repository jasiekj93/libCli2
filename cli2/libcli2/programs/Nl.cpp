#include "Nl.hpp"

#include <etl/array.h>
#include <etl/span.h>

#include <libcli2/Getopt.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/File.hpp>

using namespace cli2;
using namespace cli2::programs;

OptionList Nl::getOptions() const
{
    return {{
        { 'b', true, "style", "body numbering style: 'a' (all lines, default)" },
    }};
}

etl::string_view Nl::getSynopsis() const
{
    return "nl [-b a] [file...]";
}

static int numberLines(OutputStream& out, InputStream& in)
{
    size_t lineNum = 1;
    size_t lineStart = lineNum; (void)lineStart;

    // Buffer a line at a time
    etl::string<256> line;
    line.clear();

    while (not in.empty())
    {
        char c = in.getChar();
        if (c == '\n')
        {
            out.writeUInt(static_cast<uint64_t>(lineNum++));
            out.write("\t");
            out.write(etl::string_view(line.data(), line.size()));
            out.write("\r\n");
            line.clear();
        }
        else if (c != '\r')
        {
            if (not line.full()) line += c;
        }
    }
    // Last line without trailing newline
    if (not line.empty())
    {
        out.writeUInt(static_cast<uint64_t>(lineNum));
        out.write("\t");
        out.write(etl::string_view(line.data(), line.size()));
        out.write("\r\n");
    }
    return 0;
}

static int numberFile(OutputStream& out,
                      OutputStream& err,
                      cli2::filesystem::System& fs,
                      etl::string_view resolvedPath)
{
    auto* file = fs.createFileHandle(resolvedPath);
    if (not file or not file->open(cli2::filesystem::File::READ_ONLY))
    {
        err.write("nl: cannot open '");
        err.write(resolvedPath);
        err.write("'\r\n");
        return 1;
    }

    etl::array<uint8_t, 64> buf;
    size_t lineNum = 1;
    etl::string<256> line;
    line.clear();

    while (true)
    {
        size_t got = file->read(etl::span<uint8_t>(buf.data(), buf.size()));
        if (got == 0) break;
        for (size_t i = 0; i < got; ++i)
        {
            char c = static_cast<char>(buf[i]);
            if (c == '\n')
            {
                out.writeUInt(static_cast<uint64_t>(lineNum++));
                out.write("\t");
                out.write(etl::string_view(line.data(), line.size()));
                out.write("\r\n");
                line.clear();
            }
            else if (c != '\r')
            {
                if (not line.full()) line += c;
            }
        }
        if (got < buf.size()) break;
    }
    // Last line without trailing newline
    if (not line.empty())
    {
        out.writeUInt(static_cast<uint64_t>(lineNum));
        out.write("\t");
        out.write(etl::string_view(line.data(), line.size()));
        out.write("\r\n");
    }
    file->close();
    return 0;
}

int Nl::run(const Arguments& args, ProgramContext& ctx)
{
    // Parse options (style flag - currently ignored, all lines numbered)
    Getopt opt(args, "b:");
    int c;
    while ((c = opt.next()) != -1)
    {
        // -b a  is the only supported style; accept silently
    }
    const int firstArg = opt.optind();

    // Piped input or no file args
    if (firstArg >= static_cast<int>(args.size()))
    {
        if (not ctx.hasInput())
        {
            ctx.error.write("nl: missing file operand\r\n");
            return 1;
        }
        return numberLines(ctx.output, ctx.getInput());
    }

    if (not ctx.hasFilesystem())
    {
        ctx.error.write("nl: no filesystem available\r\n");
        return 1;
    }
    auto& fs = ctx.getFilesystem();

    int rc = 0;
    for (int i = firstArg; i < static_cast<int>(args.size()); ++i)
    {
        Path path;
        internal::PathUtils::resolve(ctx.cwd, args[i], path);
        int r = numberFile(ctx.output, ctx.error, fs, path);
        if (r) rc = r;
    }
    return rc;
}
