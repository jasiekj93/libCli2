#include "Cp.hpp"

#include <etl/array.h>
#include <etl/span.h>

#include <libcli2/Getopt.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/File.hpp>
#include <libcli2/filesystem/Info.hpp>

using namespace cli2;
using namespace cli2::programs;

OptionList Cp::getOptions() const
{
    return {{{ 'r', false, "", "copy directories recursively" }}};
}

etl::string_view Cp::getSynopsis() const
{
    return "cp [-r] <source> <dest>  |  cp [-r] <source>... <dir>";
}

// Copy a single file src → dst (dst is the full destination path).
static int copyFile(cli2::filesystem::System& fs,
                    etl::string_view src,
                    etl::string_view dst,
                    OutputStream& err)
{
    using Flags = cli2::filesystem::File::Flags;

    auto* srcFile = fs.createFileHandle(src);
    if (not srcFile or not srcFile->open(Flags::READ_ONLY))
    {
        err.write("cp: cannot read '"); err.write(src); err.write("'"); err.newline();
        return 1;
    }

    auto* dstFile = fs.createFileHandle(dst);
    if (not dstFile or
        not dstFile->open(Flags::WRITE_ONLY | Flags::CREATE | Flags::TRUNCATE))
    {
        srcFile->close();
        err.write("cp: cannot write '"); err.write(dst); err.write("'"); err.newline();
        return 1;
    }

    etl::array<uint8_t, 64> buf;
    while (true)
    {
        size_t got = srcFile->read(etl::span<uint8_t>(buf.data(), buf.size()));
        if (got == 0) break;
        dstFile->write(etl::span<const uint8_t>(buf.data(), got));
        if (got < buf.size()) break;
    }

    dstFile->sync();
    dstFile->close();
    srcFile->close();
    return 0;
}

// Determine the destination path when copying src into a directory dir.
static void destInDir(etl::string_view dir,
                      etl::string_view src,
                      Path& out)
{
    etl::string_view base = internal::PathUtils::basename(src);
    out = dir;
    if (out.back() != '/') out += '/';
    for (char c : base)
    {
        if (out.full()) break;
        out += c;
    }
}

int Cp::run(const Arguments& args, ProgramContext& ctx)
{
    if (not ctx.hasFilesystem())
    {
        ctx.error.write("cp: no filesystem available");
        ctx.error.newline();
        return 1;
    }

    bool recursive = false;
    Getopt opt(args, "rR");
    int c;
    while ((c = opt.next()) != -1)
    {
        if (c == 'r' or c == 'R') recursive = true;
    }
    const int firstArg = opt.optind();

    if (static_cast<int>(args.size()) - firstArg < 2)
    {
        ctx.error.write("cp: missing file operand");
        ctx.error.newline();
        return 1;
    }

    auto& fs = ctx.getFilesystem();
    const int lastArg = static_cast<int>(args.size()) - 1;

    // Resolve destination
    Path dst;
    internal::PathUtils::resolve(ctx.cwd, args[lastArg], dst);

    // Check if destination is a directory
    bool dstIsDir = false;
    auto info = fs.getInfo(dst);
    if (info.has_value() and
        info->type == filesystem::Info::Type::DIRECTORY)
        dstIsDir = true;

    int rc = 0;

    if (static_cast<int>(args.size()) - firstArg == 2 and not dstIsDir)
    {
        // Simple: cp <src> <dst>
        Path src;
        internal::PathUtils::resolve(ctx.cwd, args[firstArg], src);

        auto srcInfo = fs.getInfo(src);
        if (srcInfo.has_value() and
            srcInfo->type == filesystem::Info::Type::DIRECTORY)
        {
            if (not recursive)
            {
                ctx.error.write("cp: -r not specified; omitting directory '");
                ctx.error.write(src);
                ctx.error.write("'");
                ctx.error.newline();
                return 1;
            }
            // Recursive directory copy: make dst dir and copy each entry
            fs.mkdir(dst);
            auto* dir = fs.createDirectoryHandle(src);
            if (dir and dir->open())
            {
                while (true)
                {
                    auto maybe = dir->read();
                    if (not maybe.has_value()) break;
                    const auto& entry = *maybe;
                    Path entrySrc, entryDst;
                    entrySrc = src; entrySrc += '/';
                    for (char ch : entry.name) { if (entrySrc.full()) break; entrySrc += ch; }
                    entryDst = dst; entryDst += '/';
                    for (char ch : entry.name) { if (entryDst.full()) break; entryDst += ch; }
                    if (entry.type == filesystem::Info::Type::FILE)
                        rc |= copyFile(fs, entrySrc, entryDst, ctx.error);
                }
                dir->close();
            }
        }
        else
        {
            rc = copyFile(fs, src, dst, ctx.error);
        }
    }
    else
    {
        // Multi-source: all sources → directory
        if (not dstIsDir)
        {
            ctx.error.write("cp: target '");
            ctx.error.write(dst);
            ctx.error.write("' is not a directory");
            ctx.error.newline();
            return 1;
        }
        for (int i = firstArg; i < lastArg; ++i)
        {
            Path src;
            internal::PathUtils::resolve(ctx.cwd, args[i], src);
            Path fileDst;
            destInDir(dst, src, fileDst);
            rc |= copyFile(fs, src, fileDst, ctx.error);
        }
    }
    return rc;
}
