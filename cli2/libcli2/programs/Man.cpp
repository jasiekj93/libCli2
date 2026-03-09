/**
 * @file programs/Man.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/programs/Man.hpp>
#include <libcli2/internal/TerminalImpl.hpp>

namespace cli2::programs
{
    etl::string_view Man::getSynopsis() const noexcept
    {
        return "man <program>";
    }

    int Man::run(const Arguments& args, ProgramContext& ctx)
    {
        if (args.size() < 2)
        {
            ctx.output.write("Usage: man <program>\r\n");
            return 1;
        }

        if (!terminal_)
        {
            ctx.error.write("man: not attached to a terminal\r\n");
            return 1;
        }

        etl::string_view target = args[1];

        for (Program* prog : terminal_->programs())
        {
            if (prog && prog->getName() == target)
            {
                // NAME
                ctx.output.write("NAME\r\n");
                ctx.output.write("    ");
                ctx.output.write(prog->getName());
                ctx.output.write(" - ");
                ctx.output.write(prog->getDescription());
                ctx.output.write("\r\n");

                // SYNOPSIS
                etl::string_view synopsis = prog->getSynopsis();
                if (!synopsis.empty())
                {
                    ctx.output.write("\r\nSYNOPSIS\r\n");
                    ctx.output.write("    ");
                    ctx.output.write(synopsis);
                    ctx.output.write("\r\n");
                }

                // OPTIONS
                auto options = prog->getOptions();
                if (!options.empty())
                {
                    ctx.output.write("\r\nOPTIONS\r\n");
                    for (const auto& o : options)
                    {
                        ctx.output.write("    -");
                        ctx.output.putChar(o.flag);
                        if (o.hasArg)
                        {
                            ctx.output.putChar(' ');
                            ctx.output.write(o.metavar);
                        }
                        ctx.output.write("\r\n");
                        if (!o.description.empty())
                        {
                            ctx.output.write("        ");
                            ctx.output.write(o.description);
                            ctx.output.write("\r\n");
                        }
                    }
                }

                return 0;
            }
        }

        ctx.error.write("man: ");
        ctx.error.write(target);
        ctx.error.write(": no manual entry\r\n");
        return 1;
    }

} // namespace cli2::programs
