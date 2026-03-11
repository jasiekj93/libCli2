#include "Mv.hpp"

#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/Info.hpp>

using namespace cli2;
using namespace cli2::programs;

etl::string_view Mv::getSynopsis() const
{
    return "mv <source> <dest>  |  mv <source>... <dir>";
}

// Build "<dir>/<basename(src)>" into out.
static void destInDir(etl::string_view dir,
                      etl::string_view src,
                      cli2::Path& out)
{
    etl::string_view base = cli2::internal::PathUtils::basename(src);
    out = dir;
    if (out.back() != '/') out += '/';
    for (char c : base) { if (out.full()) break; out += c; }
}

int Mv::run(const Arguments& args, ProgramContext& ctx)
{
    if (not ctx.hasFilesystem())
    {
        ctx.error.write("mv: no filesystem available\r\n");
        return 1;
    }
    if (args.size() < 3)
    {
        ctx.error.write("mv: missing operand\r\n");
        return 1;
    }

    auto& fs = ctx.getFilesystem();
    const int lastArg = static_cast<int>(args.size()) - 1;

    // Resolve destination
    Path dst;
    internal::PathUtils::resolve(ctx.cwd, args[lastArg], dst);

    bool dstIsDir = false;
    auto dstInfo = fs.getInfo(dst);
    if (dstInfo.has_value() and
        dstInfo->type == filesystem::Info::Type::DIRECTORY)
        dstIsDir = true;

    int rc = 0;

    if (static_cast<int>(args.size()) == 3 and not dstIsDir)
    {
        // mv <src> <dst>
        Path src;
        internal::PathUtils::resolve(ctx.cwd, args[1], src);

        if (not fs.rename(src, dst))
        {
            ctx.error.write("mv: cannot move '");
            ctx.error.write(src);
            ctx.error.write("' to '");
            ctx.error.write(dst);
            ctx.error.write("'\r\n");
            rc = 1;
        }
    }
    else
    {
        // mv <src>... <dir>
        if (not dstIsDir)
        {
            ctx.error.write("mv: target '");
            ctx.error.write(dst);
            ctx.error.write("' is not a directory\r\n");
            return 1;
        }
        for (int i = 1; i < lastArg; ++i)
        {
            Path src;
            internal::PathUtils::resolve(ctx.cwd, args[i], src);
            Path fileDst;
            destInDir(dst, src, fileDst);

            if (not fs.rename(src, fileDst))
            {
                ctx.error.write("mv: cannot move '");
                ctx.error.write(src);
                ctx.error.write("'\r\n");
                rc = 1;
            }
        }
    }
    return rc;
}
