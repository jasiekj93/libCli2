/**
 * @file programs/Rm.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/programs/Rm.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/Info.hpp>
#include <cstdio>

namespace cli2::programs
{
    int Rm::run(const Arguments& args, ProgramContext& ctx)
    {
        if (!ctx.fs)
        {
            ctx.error.write("rm: no filesystem available\r\n");
            return 1;
        }
        if (args.size() < 2)
        {
            ctx.error.write("rm: missing operand\r\n");
            return 2;
        }

        bool recursive = false;
        bool force     = false;
        int  firstArg  = 1;

        for (int i = 1; i < static_cast<int>(args.size()); ++i)
        {
            if (args[i][0] == '-')
            {
                const char* f = args[i].c_str() + 1;
                while (*f)
                {
                    if (*f == 'r' || *f == 'R') recursive = true;
                    if (*f == 'f')              force     = true;
                    ++f;
                }
                firstArg = i + 1;
            }
        }

        int rc = 0;
        for (int i = firstArg; i < static_cast<int>(args.size()); ++i)
        {
            char path[Configuration::MAX_PATH_LENGTH];
            internal::PathUtils::resolve(ctx.cwd, args[i], path, sizeof(path));

            auto info = ctx.fs->getInfo(path);
            if (!info.has_value())
            {
                if (!force)
                {
                    ctx.error.write("rm: cannot remove '");
                    ctx.error.write(path);
                    ctx.error.write("': No such file or directory\r\n");
                    rc = 1;
                }
                continue;
            }

            bool isDir = (info->type == libcli2::filesystem::Info::Type::DIRECTORY);

            if (isDir && !recursive)
            {
                ctx.error.write("rm: cannot remove '");
                ctx.error.write(path);
                ctx.error.write("': Is a directory\r\n");
                rc = 1;
                continue;
            }

            if (isDir)
            {
                if (!removeRecursive(ctx, path))
                {
                    if (!force)
                    {
                        ctx.error.write("rm: failed to remove '");
                        ctx.error.write(path);
                        ctx.error.write("'\r\n");
                        rc = 1;
                    }
                }
            }
            else
            {
                if (!ctx.fs->remove(path) && !force)
                {
                    ctx.error.write("rm: cannot remove '");
                    ctx.error.write(path);
                    ctx.error.write("'\r\n");
                    rc = 1;
                }
            }
        }
        return rc;
    }

    bool Rm::removeRecursive(ProgramContext& ctx, const char* path)
    {
        auto* dir = ctx.fs->createDirectoryHandle(path);
        if (!dir || !dir->open())
            return ctx.fs->remove(path);

        bool ok = true;
        while (true)
        {
            auto entry = dir->read();
            if (!entry.has_value()) break;
            if (entry->name == "." || entry->name == "..") continue;

            char child[Configuration::MAX_PATH_LENGTH];
            ::snprintf(child, sizeof(child), "%s/%s", path, entry->name.c_str());

            if (entry->type == libcli2::filesystem::Info::Type::DIRECTORY)
                ok &= removeRecursive(ctx, child);
            else
                ok &= ctx.fs->remove(child);
        }
        dir->close();
        ok &= ctx.fs->remove(path);
        return ok;
    }

} // namespace cli2::programs
