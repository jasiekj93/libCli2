#pragma once

/**
 * @file programs/Rm.hpp
 * @brief Remove files or directories.
 *
 * Synopsis:  rm [-r] [-f] <path> [path...]
 *   -r   remove directories and their contents recursively
 *   -f   suppress error messages for non-existent paths
 */

#include <libcli2/Program.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/System.hpp>
#include <libcli2/filesystem/Info.hpp>

namespace cli2::programs
{
    class Rm : public Program
    {
    public:
        Rm() noexcept : Program("rm", "Remove files or directories") {}

        int run(const Arguments& args, ProgramContext& ctx) override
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
                if (args[i] == "-r" || args[i] == "-rf" || args[i] == "-fr")
                    recursive = true;
                if (args[i] == "-f" || args[i] == "-rf" || args[i] == "-fr")
                    force = true;
                if (args[i][0] == '-')
                    firstArg = i + 1;
            }

            int rc = 0;
            for (int i = firstArg; i < static_cast<int>(args.size()); ++i)
            {
                char path[Configuration::MAX_PATH_LENGTH];
                internal::PathUtils::resolve(ctx.cwd, args[i].c_str(),
                                             path, sizeof(path));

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

                if (info->type == libcli2::filesystem::Info::Type::DIRECTORY)
                {
                    if (!recursive)
                    {
                        ctx.error.write("rm: cannot remove '");
                        ctx.error.write(path);
                        ctx.error.write("': is a directory (use -r)\r\n");
                        rc = 1;
                        continue;
                    }
                    if (!removeRecursive(ctx, path))
                        rc = 1;
                }
                else
                {
                    if (!ctx.fs->remove(path))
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

    private:
        bool removeRecursive(ProgramContext& ctx, const char* path)
        {
            auto dir = ctx.fs->createDirectoryHandle(path);
            if (!dir) return ctx.fs->remove(path);

            dir->open();
            // Collect children names first to avoid re-entry issue
            etl::vector<etl::string<Configuration::MAX_PATH_LENGTH>,
                        Configuration::MAX_DIR_ENTRIES> children;

            while (auto entry = dir->read())
            {
                if (entry->name == "." || entry->name == "..") continue;
                char child[Configuration::MAX_PATH_LENGTH];
                ::snprintf(child, sizeof(child), "%s/%s",
                           path, entry->name.c_str());
                children.emplace_back(child);
            }
            dir->close();

            bool ok = true;
            for (auto& child : children)
            {
                auto ci = ctx.fs->getInfo(child.c_str());
                if (ci && ci->type == libcli2::filesystem::Info::Type::DIRECTORY)
                    ok &= removeRecursive(ctx, child.c_str());
                else
                    ok &= ctx.fs->remove(child.c_str());
            }
            ok &= ctx.fs->remove(path);
            return ok;
        }
    };

} // namespace cli2::programs
