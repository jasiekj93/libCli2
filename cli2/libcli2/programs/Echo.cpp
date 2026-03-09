/**
 * @file programs/Echo.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/programs/Echo.hpp>
#include <libcli2/Getopt.hpp>

namespace cli2::programs
{
    OptionList Echo::getOptions() const noexcept
    {
        return {{{ 'n', false, "", "do not append trailing newline" }}};
    }

    etl::string_view Echo::getSynopsis() const noexcept
    {
        return "echo [-n] [text...]";
    }

    int Echo::run(const Arguments& args, ProgramContext& ctx)
    {
        bool newline = true;
        Getopt opt(args, "n");
        int c;
        while ((c = opt.next()) != -1)
        {
            if (c == 'n') newline = false;
        }
        const int first = opt.optind();
        for (int i = first; i < static_cast<int>(args.size()); ++i)
        {
            if (i > first) ctx.output.putChar(' ');
            ctx.output.write(etl::string_view(args[i].c_str(), args[i].size()));
        }
        if (newline) ctx.output.newline();
        return 0;
    }

} // namespace cli2::programs
