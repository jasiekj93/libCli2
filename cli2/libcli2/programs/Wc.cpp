#include "Wc.hpp"

#include <etl/array.h>
#include <etl/span.h>

#include <libcli2/Getopt.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/File.hpp>

using namespace cli2;
using namespace cli2::programs;

OptionList Wc::getOptions() const
{
    return {{
        { 'l', false, "", "print the line count" },
        { 'w', false, "", "print the word count" },
        { 'c', false, "", "print the byte count" },
    }};
}

etl::string_view Wc::getSynopsis() const
{
    return "wc [-l] [-w] [-c] [file...]";
}

struct WcCounts { size_t lines = 0; size_t words = 0; size_t bytes = 0; };

static WcCounts countStream(InputStream& in)
{
    WcCounts cnt;
    bool inWord = false;
    while (not in.empty())
    {
        char c = in.getChar();
        ++cnt.bytes;
        if (c == '\n') ++cnt.lines;
        bool space = (c == ' ' || c == '\t' || c == '\n' || c == '\r');
        if (not space && not inWord) { ++cnt.words; inWord = true; }
        else if (space) { inWord = false; }
    }
    return cnt;
}

static WcCounts countFile(cli2::filesystem::System& fs,
                           etl::string_view path,
                           OutputStream& err)
{
    WcCounts cnt;
    auto* file = fs.createFileHandle(path);
    if (not file or not file->open(cli2::filesystem::File::READ_ONLY))
    {
        err.write("wc: cannot open '");
        err.write(path);
        err.write("'\r\n");
        return cnt;
    }

    etl::array<uint8_t, 64> buf;
    bool inWord = false;

    while (true)
    {
        size_t got = file->read(etl::span<uint8_t>(buf.data(), buf.size()));
        if (got == 0) break;
        cnt.bytes += got;
        for (size_t i = 0; i < got; ++i)
        {
            char c = static_cast<char>(buf[i]);
            if (c == '\n') ++cnt.lines;
            bool space = (c == ' ' || c == '\t' || c == '\n' || c == '\r');
            if (not space && not inWord) { ++cnt.words; inWord = true; }
            else if (space) { inWord = false; }
        }
        if (got < buf.size()) break;
    }
    file->close();
    return cnt;
}

static void printCounts(OutputStream& out,
                        const WcCounts& cnt,
                        bool showLines, bool showWords, bool showBytes,
                        etl::string_view label)
{
    if (showLines) { out.writeUInt(static_cast<uint64_t>(cnt.lines)); out.putChar(' '); }
    if (showWords) { out.writeUInt(static_cast<uint64_t>(cnt.words)); out.putChar(' '); }
    if (showBytes) { out.writeUInt(static_cast<uint64_t>(cnt.bytes)); out.putChar(' '); }
    if (not label.empty()) out.write(label);
    out.write("\r\n");
}

int Wc::run(const Arguments& args, ProgramContext& ctx)
{
    bool showLines = false, showWords = false, showBytes = false;

    Getopt opt(args, "lwc");
    int c;
    while ((c = opt.next()) != -1)
    {
        if (c == 'l') showLines = true;
        else if (c == 'w') showWords = true;
        else if (c == 'c') showBytes = true;
    }
    // If none specified, show all
    if (not showLines && not showWords && not showBytes)
        showLines = showWords = showBytes = true;

    const int firstArg = opt.optind();

    // Piped input
    if (firstArg >= static_cast<int>(args.size()))
    {
        if (not ctx.hasInput())
        {
            ctx.error.write("wc: missing file operand\r\n");
            return 1;
        }
        WcCounts cnt = countStream(ctx.getInput());
        printCounts(ctx.output, cnt, showLines, showWords, showBytes, "");
        return 0;
    }

    if (not ctx.hasFilesystem())
    {
        ctx.error.write("wc: no filesystem available\r\n");
        return 1;
    }
    auto& fs = ctx.getFilesystem();

    WcCounts total;
    int rc = 0;

    for (int i = firstArg; i < static_cast<int>(args.size()); ++i)
    {
        Path path;
        internal::PathUtils::resolve(ctx.cwd, args[i], path);

        WcCounts cnt = countFile(fs, path, ctx.error);
        total.lines += cnt.lines;
        total.words += cnt.words;
        total.bytes += cnt.bytes;

        printCounts(ctx.output, cnt, showLines, showWords, showBytes, args[i]);
    }

    if (args.size() - firstArg > 1)
        printCounts(ctx.output, total, showLines, showWords, showBytes, "total");

    return rc;
}
