#include "Mount.hpp"

#include <libcli2/Getopt.hpp>

using namespace cli2;
using namespace cli2::programs;

OptionList Mount::getOptions() const
{
    return {{{ 'u', false, "", "unmount the filesystem" }}};
}

etl::string_view Mount::getSynopsis() const
{
    return "mount [-u]";
}

int Mount::run(const Arguments& args, ProgramContext& ctx)
{
    if (not ctx.hasFilesystem())
    {
        ctx.error.write("mount: no filesystem available\r\n");
        return 1;
    }
    auto& fs = ctx.getFilesystem();

    bool doUnmount = false;
    Getopt opt(args, "u");
    int c;
    while ((c = opt.next()) != -1)
    {
        if (c == 'u')
            doUnmount = true;
    }

    if (doUnmount)
    {
        if (not fs.unmount())
        {
            ctx.error.write("mount: unmount failed\r\n");
            return 1;
        }
        ctx.output.write("Filesystem unmounted.\r\n");
    }
    else
    {
        if (not fs.mount())
        {
            ctx.error.write("mount: mount failed\r\n");
            return 1;
        }
        ctx.output.write("Filesystem mounted.\r\n");
    }
    return 0;
}
