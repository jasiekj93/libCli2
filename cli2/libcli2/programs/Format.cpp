#include "Format.hpp"

#include <libcli2/Getopt.hpp>

using namespace cli2;
using namespace cli2::programs;

OptionList Format::getOptions() const
{
    return {{{ 'y', false, "", "confirm the format operation" }}};
}

etl::string_view Format::getSynopsis() const
{
    return "format -y";
}

int Format::run(const Arguments& args, ProgramContext& ctx)
{
    if (not ctx.hasFilesystem())
    {
        ctx.error.write("format: no filesystem available");
        ctx.error.newline();
        return 1;
    }

    bool confirmed = false;
    Getopt opt(args, "y");
    int c;
    while ((c = opt.next()) != -1)
    {
        if (c == 'y')
            confirmed = true;
    }

    if (not confirmed)
    {
        ctx.error.write("format: use -y flag to confirm formatting");
        ctx.error.newline();
        ctx.error.write("WARNING: this will erase all data on the filesystem!");
        ctx.error.newline();
        return 1;
    }

    auto& fs = ctx.getFilesystem();
    if (not fs.format())
    {
        ctx.error.write("format: format failed");
        ctx.error.newline();
        return 1;
    }
    ctx.output.write("Filesystem formatted.");
    ctx.output.newline();
    return 0;
}
