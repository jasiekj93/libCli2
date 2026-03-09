/**
 * @file programs/Echo.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/programs/Echo.hpp>

namespace cli2::programs
{
    int Echo::run(const Arguments& args, ProgramContext& ctx)
    {
        bool newline = true;
        int  first   = 1;

        if (args.size() > 1 && args[1] == "-n")
        {
            newline = false;
            first   = 2;
        }

        for (int i = first; i < static_cast<int>(args.size()); ++i)
        {
            if (i > first) ctx.output.putChar(' ');
            ctx.output.write(etl::string_view(args[i].c_str(), args[i].size()));
        }
        if (newline) ctx.output.newline();
        return 0;
    }

} // namespace cli2::programs
