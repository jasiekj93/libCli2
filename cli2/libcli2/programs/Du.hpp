#pragma once

/**
 * @file programs/Du.hpp
 * @brief Display filesystem disk usage.
 *
 * Synopsis:  du [-h]
 *   -h   human-readable sizes (K / M / G)
 *
 * Reports allocated blocks and total blocks via
 * filesystem::System::getAllocatedBlocks() / getBlockCount().
 * Block size is assumed to be 512 bytes (FAT default).
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Du : public Program
    {
        static constexpr size_t BLOCK_SIZE = 512u;

    public:
        Du() noexcept : Program("du", "Display filesystem disk usage") {}

        int run(const Arguments& args, ProgramContext& ctx) override
        {
            if (!ctx.fs)
            {
                ctx.error.write("du: no filesystem available\r\n");
                return 1;
            }

            bool human = false;
            for (int i = 1; i < static_cast<int>(args.size()); ++i)
                if (args[i] == "-h") human = true;

            const size_t total     = ctx.fs->getBlockCount()      * BLOCK_SIZE;
            const size_t used      = ctx.fs->getAllocatedBlocks()  * BLOCK_SIZE;
            const size_t available = (total >= used) ? (total - used) : 0u;
            const size_t pct       = total ? (used * 100u / total) : 0u;

            // Header row
            ctx.output.write("Filesystem    ");
            ctx.output.write(human ? "       Size" : "      Bytes");
            ctx.output.write(human ? "       Used" : "       Used");
            ctx.output.write(human ? "  Available" : "  Available");
            ctx.output.write("  Use%\r\n");

            // Data row
            ctx.output.write("(mounted)     ");
            writeSize(ctx.output, total,     human);
            ctx.output.putChar(' ');
            writeSize(ctx.output, used,      human);
            ctx.output.putChar(' ');
            writeSize(ctx.output, available, human);
            ctx.output.write("  ");
            ctx.output.writeUInt(pct);
            ctx.output.write("%\r\n");
            return 0;
        }

    private:
        static void writeSize(OutputStream& out, size_t bytes, bool human)
        {
            if (!human)
            {
                // Right-aligned decimal, 10 chars
                char buf[12];
                int  len = 0;
                size_t v = bytes;
                if (v == 0) { buf[len++] = '0'; }
                else { while (v) { buf[len++] = '0' + static_cast<char>(v % 10); v /= 10; } }
                // reverse
                for (int a = 0, b = len - 1; a < b; ++a, --b)
                {
                    char t = buf[a]; buf[a] = buf[b]; buf[b] = t;
                }
                buf[len] = '\0';
                // pad to 10
                for (int p = len; p < 10; ++p) out.putChar(' ');
                out.write(buf);
            }
            else
            {
                // Human-readable: pick unit
                struct { size_t factor; const char* suffix; } units[] = {
                    { 1024ull * 1024ull * 1024ull, "G" },
                    { 1024ull * 1024ull,           "M" },
                    { 1024ull,                     "K" },
                    { 1,                           "B" }
                };
                for (auto& u : units)
                {
                    if (bytes >= u.factor || u.factor == 1)
                    {
                        size_t val  = bytes / u.factor;
                        size_t frac = (bytes % u.factor) * 10 / u.factor;
                        // Format as "val.fracU" right-aligned in 9 chars
                        char buf[12];
                        ::snprintf(buf, sizeof(buf), "%zu.%zu%s",
                                   val, frac, u.suffix);
                        int len = static_cast<int>(::strlen(buf));
                        for (int p = len; p < 9; ++p) out.putChar(' ');
                        out.write(buf);
                        break;
                    }
                }
            }
        }
    };

} // namespace cli2::programs
