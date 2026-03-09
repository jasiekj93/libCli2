#pragma once

/**
 * @file programs/Echo.hpp
 * @brief Print arguments to stdout.
 *
 * Synopsis:  echo [-n] [text...]
 *   -n   do not append a newline
 */

#include <libcli2/Program.hpp>
#include <cstring>

namespace cli2::programs
{
    class Echo : public Program
    {
    public:
        Echo() noexcept : Program("echo", "Print arguments to stdout") {}

        int run(const Arguments& args, ProgramContext& ctx) override
        {
            bool newline  = true;
            int  first    = 1;

            if (args.size() > 1 && args[1] == "-n")
            {
                newline = false;
                first   = 2;
            }

            for (int i = first; i < static_cast<int>(args.size()); ++i)
            {
                if (i > first) ctx.output.putChar(' ');
                ctx.output.write(args[i].c_str());
            }
            if (newline) ctx.output.newline();
            return 0;
        }
    };

} // namespace cli2::programs
