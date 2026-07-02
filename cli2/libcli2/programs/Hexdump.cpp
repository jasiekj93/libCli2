#include "Hexdump.hpp"

#include <etl/array.h>
#include <etl/span.h>

#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/File.hpp>

using namespace cli2;
using namespace cli2::programs;


static void writeHexByte(cli2::OutputStream& out, uint8_t byte)
{
    static constexpr char HEX[] = "0123456789abcdef";
    out.putChar(HEX[(byte >> 4) & 0xfu]);
    out.putChar(HEX[byte & 0xfu]);
}

static void writeHexOffset(cli2::OutputStream& out, uint32_t offset)
{
    static constexpr char HEX[] = "0123456789abcdef";
    for (int shift = 28; shift >= 0; shift -= 4)
        out.putChar(HEX[(offset >> shift) & 0xfu]);
}


etl::string_view Hexdump::getSynopsis() const 
{
    return "hexdump <path>";
}

int Hexdump::run(const Arguments& args, ProgramContext& ctx)
{
    if (args.size() < 2)
    {
        ctx.error.write("hexdump: missing file operand");
        ctx.error.newline();
        return 1;
    }
    if (not ctx.hasFilesystem())
    {
        ctx.error.write("hexdump: no filesystem available");
        ctx.error.newline();
        return 1;
    }
    auto& fs = ctx.getFilesystem();

    Path path;
    internal::PathUtils::resolve(ctx.cwd, args[1], path);

    auto* file = fs.createFileHandle(path);
    if (not file or not file->open(cli2::filesystem::File::READ_ONLY))
    {
        ctx.error.write("hexdump: cannot open '");
        ctx.error.write(path);
        ctx.error.write("'");
        ctx.error.newline();
        return 1;
    }

    static constexpr size_t ROW = 16;
    etl::array<uint8_t, ROW> row;

    uint32_t offset = 0;

    while (true)
    {
        size_t got = file->read(etl::span<uint8_t>(row.data(), ROW));
        if (got == 0) 
            break;

        // --- offset --------------------------------------------------
        writeHexOffset(ctx.output, offset);
        ctx.output.write("  ");

        // --- hex bytes -----------------------------------------------
        for (size_t i = 0; i < ROW; ++i)
        {
            if (i < got)
                writeHexByte(ctx.output, row[i]);
            else
                ctx.output.write("  ");    // padding for short last row

            ctx.output.putChar(' ');
            if (i == 7) ctx.output.putChar(' '); // extra gap in the middle
        }

        // --- ASCII sidebar -------------------------------------------
        ctx.output.write(" |");
        for (size_t i = 0; i < got; ++i)
        {
            char c = static_cast<char>(row[i]);
            ctx.output.putChar((c >= 0x20 && c < 0x7f) ? c : '.');
        }
        ctx.output.write("|");
        ctx.output.newline();

        offset += static_cast<uint32_t>(got);
        if (got < ROW) 
            break; // EOF
    }

    // Final offset line (like `xxd` / `od` style)
    writeHexOffset(ctx.output, offset);
    ctx.output.newline();

    file->close();
    return 0;
}