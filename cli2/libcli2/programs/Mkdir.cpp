#include "Mkdir.hpp"

#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/Getopt.hpp>

using namespace cli2;
using namespace cli2::programs;

OptionList Mkdir::getOptions() const 
{
    return {{{ 'p', false, "", "no error if existing, create parents as needed" }}};
}

etl::string_view Mkdir::getSynopsis() const 
{
    return "mkdir [-p] <dir> [dir...]";
}

int Mkdir::run(const Arguments& args, ProgramContext& ctx)
{
    if (not ctx.hasFilesystem())
    {
        ctx.error.write("mkdir: no filesystem available\r\n");
        return 1;
    }
    if (args.size() < 2)
    {
        ctx.error.write("mkdir: missing operand\r\n");
        return 2;
    }
    auto& fs = ctx.getFilesystem();

    bool parents = false;
    Getopt opt(args, "p");
    int c;
    while ((c = opt.next()) != -1)
    {
        if (c == 'p') 
            parents = true;
    }
    const int firstArg = opt.optind();

    int rc = 0;
    for (int i = firstArg; i < static_cast<int>(args.size()); ++i)
    {
        etl::string<Configuration::MAX_PATH_LENGTH> path;
        internal::PathUtils::resolve(ctx.cwd, args[i], path);

        if (parents)
        {
            for (size_t k = 1; k <= path.size(); ++k)
            {
                if (k == path.size() or path[k] == '/')
                {
                    fs.mkdir(etl::string_view(path.data(), k));
                }
            }
        }
        else
        {
            if (not fs.mkdir(path))
            {
                ctx.error.write("mkdir: cannot create '" );
                ctx.error.write(path);
                ctx.error.write("'\r\n");
                rc = 1;
            }
        }
    }
    return rc;
}
