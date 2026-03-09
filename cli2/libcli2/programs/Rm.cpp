/**
 * @file programs/Rm.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/programs/Rm.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/Info.hpp>
#include <libcli2/Getopt.hpp>

namespace cli2::programs
{
    OptionList Rm::getOptions() const noexcept
    {
        return {{{'r', false, "", "remove directories and their contents recursively"},
                 {'f', false, "", "ignore nonexistent files, never prompt"}}};
    }

    etl::string_view Rm::getSynopsis() const noexcept
    {
        return "rm [-r] [-f] <path> [path...]";
    }

    int Rm::run(const Arguments& args, ProgramContext& ctx)
    {
        if (!ctx.hasFilesystem())
        {
            ctx.error.write("rm: no filesystem available\r\n");
            return 1;
        }
        if (args.size() < 2)
        {
            ctx.error.write("rm: missing operand\r\n");
            return 2;
        }
        auto& fs = ctx.getFilesystem();

        bool recursive = false;
        bool force     = false;

        Getopt opt(args, "rfR");
        int c;
        while ((c = opt.next()) != -1)
        {
            if (c == 'r' || c == 'R') recursive = true;
            if (c == 'f')             force     = true;
        }
        const int firstArg = opt.optind();

        int rc = 0;
        for (int i = firstArg; i < static_cast<int>(args.size()); ++i)
        {
            etl::string<Configuration::MAX_PATH_LENGTH> path;
            internal::PathUtils::resolve(ctx.cwd, args[i], path);

            auto info = fs.getInfo(path);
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
                if (!removeRecursive(ctx, path) && !force)
                {
                    ctx.error.write("rm: failed to remove '");
                    ctx.error.write(path);
                    ctx.error.write("'\r\n");
                    rc = 1;
                }
            }
            else
            {
                if (!fs.remove(path) && !force)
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

    bool Rm::removeRecursive(ProgramContext& ctx, etl::string_view path)
    {
        auto& fs   = ctx.getFilesystem();
        auto* dir  = fs.createDirectoryHandle(path);
        if (!dir || !dir->open())
            return fs.remove(path);

        bool ok = true;
        while (true)
        {
            auto entry = dir->read();
            if (!entry.has_value()) break;
            if (entry->name == "." || entry->name == "..") continue;

            etl::string<Configuration::MAX_PATH_LENGTH> child;
            child.assign(path.data(), path.size());
            child += '/';
            child += entry->name.c_str();

            if (entry->type == libcli2::filesystem::Info::Type::DIRECTORY)
                ok &= removeRecursive(ctx, child);
            else
                ok &= fs.remove(child);
        }
        dir->close();
        ok &= fs.remove(path);
        return ok;
    }

} // namespace cli2::programs

