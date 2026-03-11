#include "Echo.hpp"

#include <libcli2/Getopt.hpp>

using namespace cli2;
using namespace cli2::programs;

OptionList Echo::getOptions() const 
{
    return {{{ 'n', false, "", "do not append trailing newline" }}};
}

etl::string_view Echo::getSynopsis() const 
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
        if (c == 'n') 
            newline = false;
    }

    const int first = opt.optind();

    for (int i = first; i < static_cast<int>(args.size()); ++i)
    {
        if (i > first) ctx.output.putChar(' ');
        ctx.output.write(etl::string_view(args[i].c_str(), args[i].size()));
    }

    if (newline) 
        ctx.output.newline();

    return 0;
}