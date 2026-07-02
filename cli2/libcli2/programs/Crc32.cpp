#include "Crc32.hpp"

#include <etl/array.h>
#include <etl/span.h>

#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/File.hpp>

using namespace cli2;
using namespace cli2::programs;

// ---------------------------------------------------------------------------
// CRC-32 (ISO 3309 / ITU-T V.42 polynomial 0xEDB88320, reflected)
// Table-driven, entirely stack-based – no heap.
// ---------------------------------------------------------------------------

static constexpr uint32_t CRC32_POLY = 0xEDB88320u;

static uint32_t crc32Update(uint32_t crc, const uint8_t* buf, size_t len)
{
    // Generate table on the fly (32 × 4 B on the stack – fine for embedded)
    uint32_t table[256];
    for (uint32_t i = 0; i < 256u; ++i)
    {
        uint32_t v = i;
        for (int j = 0; j < 8; ++j)
            v = (v >> 1) ^ (CRC32_POLY & ~((v & 1u) - 1u));
        table[i] = v;
    }

    crc = ~crc;
    for (size_t i = 0; i < len; ++i)
        crc = (crc >> 8) ^ table[(crc ^ buf[i]) & 0xFFu];
    return ~crc;
}

static void writeHex32(OutputStream& out, uint32_t v)
{
    static constexpr char HEX[] = "0123456789abcdef";
    for (int shift = 28; shift >= 0; shift -= 4)
        out.putChar(HEX[(v >> shift) & 0xFu]);
}

// ---------------------------------------------------------------------------

etl::string_view Crc32::getSynopsis() const
{
    return "crc32 <file> [file...]";
}

int Crc32::run(const Arguments& args, ProgramContext& ctx)
{
    if (args.size() < 2)
    {
        ctx.error.write("crc32: missing file operand");
        ctx.error.newline();
        return 1;
    }
    if (not ctx.hasFilesystem())
    {
        ctx.error.write("crc32: no filesystem available");
        ctx.error.newline();
        return 1;
    }
    auto& fs = ctx.getFilesystem();

    int rc = 0;

    for (size_t i = 1; i < args.size(); ++i)
    {
        Path path;
        internal::PathUtils::resolve(ctx.cwd, args[i], path);

        auto* file = fs.createFileHandle(path);
        if (not file or not file->open(filesystem::File::READ_ONLY))
        {
            ctx.error.write("crc32: cannot open '");
            ctx.error.write(path);
            ctx.error.write("'");
            ctx.error.newline();
        }

        etl::array<uint8_t, 64> buf;
        uint32_t crc = 0;

        while (true)
        {
            size_t got = file->read(etl::span<uint8_t>(buf.data(), buf.size()));
            if (got == 0) break;
            crc = crc32Update(crc, buf.data(), got);
            if (got < buf.size()) break;
        }
        file->close();

        writeHex32(ctx.output, crc);
        ctx.output.putChar(' ');
        ctx.output.putChar(' ');
        ctx.output.write(path);
        ctx.output.newline();
    }
    return rc;
}
