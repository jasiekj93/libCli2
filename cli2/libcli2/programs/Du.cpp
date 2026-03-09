/**
 * @file programs/Du.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/programs/Du.hpp>
#include <libcli2/OutputStream.hpp>
#include <libcli2/Getopt.hpp>

namespace cli2::programs
{
    OptionList Du::getOptions() const noexcept
    {
        return {{{ 'h', false, "", "print sizes in human-readable format (K/M/G)" }}};
    }

    etl::string_view Du::getSynopsis() const noexcept
    {
        return "du [-h]";
    }

    int Du::run(const Arguments& args, ProgramContext& ctx)
    {
        if (!ctx.hasFilesystem())
        {
            ctx.error.write("du: no filesystem available\r\n");
            return 1;
        }
        auto& fs = ctx.getFilesystem();

        bool human = false;
        Getopt opt(args, "h");
        int c;
        while ((c = opt.next()) != -1)
        {
            if (c == 'h') human = true;
        }

        size_t total     = fs.getBlockCount();
        size_t allocated = fs.getAllocatedBlocks();
        size_t available = (allocated <= total) ? (total - allocated) : 0u;

        size_t totalBytes     = total     * BLOCK_SIZE;
        size_t allocatedBytes = allocated * BLOCK_SIZE;
        size_t availableBytes = available * BLOCK_SIZE;

        ctx.output.write("Size:      ");
        writeSize(ctx.output, totalBytes, human);
        ctx.output.write("\r\n");

        ctx.output.write("Used:      ");
        writeSize(ctx.output, allocatedBytes, human);
        ctx.output.write("\r\n");

        ctx.output.write("Available: ");
        writeSize(ctx.output, availableBytes, human);
        ctx.output.write("\r\n");

        if (total > 0)
        {
            size_t pct = (allocated * 100u) / total;
            ctx.output.write("Use%:      ");
            ctx.output << (uint64_t)pct;
            ctx.output.write("%\r\n");
        }

        return 0;
    }

    void Du::writeSize(OutputStream& out, size_t bytes, bool human)
    {
        if (!human)
        {
            out << (uint64_t)bytes;
            return;
        }

        static const char* units[] = { " B", " K", " M", " G" };
        size_t val  = bytes;
        int    unit = 0;

        while (val >= 1024u && unit < 3)
        {
            val = val / 1024u;
            ++unit;
        }

        out << (uint64_t)val;
        out.write(units[unit]);
    }

} // namespace cli2::programs
