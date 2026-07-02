#include "Man.hpp"

#include <libcli2/Terminal.hpp>

using namespace cli2;
using namespace cli2::programs;

etl::string_view Man::getSynopsis() const 
{
    return "man <program>";
}

int Man::run(const Arguments& args, ProgramContext& ctx)
{
    if (args.size() < 2)
    {
        ctx.output.write("Usage: man <program>");
        ctx.output.newline();
        return 1;
    }

    if (not terminal)
    {
        ctx.error.write("man: not attached to a terminal");
        ctx.error.newline();
        return 1;
    }

    etl::string_view target = args[1];

    for (auto* prog : terminal->getPrograms())
    {
        if (prog and prog->getName() == target)
        {
            // NAME
            ctx.output.write("NAME");
            ctx.output.newline();
            ctx.output.write("    ");
            ctx.output.write(prog->getName());
            ctx.output.write(" - ");
            ctx.output.write(prog->getDescription());
            ctx.output.newline();

            // SYNOPSIS
            etl::string_view synopsis = prog->getSynopsis();
            if (not synopsis.empty())
            {
                ctx.output.newline();
                ctx.output.write("SYNOPSIS");
                ctx.output.newline();
                ctx.output.write("    ");
                ctx.output.write(synopsis);
                ctx.output.newline();
            }

            // OPTIONS
            auto options = prog->getOptions();
            if (not options.empty())
            {
                ctx.output.newline();
                ctx.output.write("OPTIONS");
                ctx.output.newline();
                for (const auto& option : options)
                {
                    ctx.output.write("    -");
                    ctx.output.putChar(option.flag);
                    if (option.hasArg)
                    {
                        ctx.output.putChar(' ');
                        ctx.output.write(option.metavar);
                    }
                    ctx.output.newline();
                    if (not option.description.empty())
                    {
                        ctx.output.write("        ");
                        ctx.output.write(option.description);
                        ctx.output.newline();
                    }
                }
            }

            return 0;
        }
    }

    ctx.error.write("man: ");
    ctx.error.write(target);
    ctx.error.write(": no manual entry");
    ctx.error.newline();
    return 1;
}