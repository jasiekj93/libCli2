#include "Truncate.hpp"

#include <cstdlib>

#include <libcli2/Getopt.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/File.hpp>

using namespace cli2;
using namespace cli2::programs;

OptionList Truncate::getOptions() const
{
    return {{{ 's', true, "size", "set size of each file to SIZE bytes" }}};
}

etl::string_view Truncate::getSynopsis() const
{
    return "truncate -s <size> <file> [file...]";
}

int Truncate::run(const Arguments& args, ProgramContext& ctx)
{
    if (not ctx.hasFilesystem())
    {
        ctx.error.write("truncate: no filesystem available\r\n");
        return 1;
    }

    etl::string_view sizeStr;
    bool sizeSet = false;

    Getopt opt(args, "s:");
    int c;
    while ((c = opt.next()) != -1)
    {
        if (c == 's') { sizeStr = opt.getOptarg(); sizeSet = true; }
        else
        {
            ctx.error.write("truncate: unknown option\r\n");
            return 1;
        }
    }

    if (not sizeSet)
    {
        ctx.error.write("truncate: missing -s option\r\n");
        return 1;
    }

    const int firstArg = opt.optind();
    if (firstArg >= static_cast<int>(args.size()))
    {
        ctx.error.write("truncate: missing file operand\r\n");
        return 1;
    }

    // Parse target size (plain non-negative integer only)
    size_t targetSize = 0;
    for (char ch : sizeStr)
    {
        if (ch < '0' || ch > '9')
        {
            ctx.error.write("truncate: invalid size '");
            ctx.error.write(sizeStr);
            ctx.error.write("'\r\n");
            return 1;
        }
        targetSize = targetSize * 10u + static_cast<size_t>(ch - '0');
    }

    auto& fs = ctx.getFilesystem();
    int rc = 0;

    for (int i = firstArg; i < static_cast<int>(args.size()); ++i)
    {
        Path path;
        internal::PathUtils::resolve(ctx.cwd, args[i], path);

        auto* file = fs.createFileHandle(path);
        if (not file or
            not file->open(filesystem::File::READ_WRITE |
                           filesystem::File::CREATE))
        {
            ctx.error.write("truncate: cannot open '");
            ctx.error.write(path);
            ctx.error.write("'\r\n");
            rc = 1;
            continue;
        }

        if (not file->truncate(targetSize))
        {
            ctx.error.write("truncate: failed to truncate '");
            ctx.error.write(path);
            ctx.error.write("'\r\n");
            rc = 1;
        }

        file->sync();
        file->close();
    }
    return rc;
}
