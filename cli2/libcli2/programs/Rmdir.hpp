#pragma once

/**
 * @file programs/Rmdir.hpp
 * @brief Remove empty directories.
 *
 * Synopsis:  rmdir <dir> [dir...]
 */

#include <libcli2/Program.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/Info.hpp>

namespace cli2::programs
{
    class Rmdir : public Program
    {
    public:
        Rmdir() noexcept : Program("rmdir", "Remove empty directories") {}

        int run(const Arguments& args, ProgramContext& ctx) override
        {
            if (!ctx.fs)
            {
                ctx.error.write("rmdir: no filesystem available\r\n");
                return 1;
            }
            if (args.size() < 2)
            {
                ctx.error.write("rmdir: missing operand\r\n");
                return 2;
            }

            int rc = 0;
            for (int i = 1; i < static_cast<int>(args.size()); ++i)
            {
                char path[Configuration::MAX_PATH_LENGTH];
                internal::PathUtils::resolve(ctx.cwd, args[i].c_str(),
                                             path, sizeof(path));

                auto info = ctx.fs->getInfo(path);
                if (!info.has_value())
                {
                    ctx.error.write("rmdir: '");
                    ctx.error.write(path);
                    ctx.error.write("': No such file or directory\r\n");
                    rc = 1;
                    continue;
                }
                if (info->type != libcli2::filesystem::Info::Type::DIRECTORY)
                {
                    ctx.error.write("rmdir: '");
                    ctx.error.write(path);
                    ctx.error.write("': Not a directory\r\n");
                    rc = 1;
                    continue;
                }
                if (!ctx.fs->remove(path))
                {
                    ctx.error.write("rmdir: failed to remove '");
                    ctx.error.write(path);
                    ctx.error.write("' (maybe not empty?)\r\n");
                    rc = 1;
                }
            }
            return rc;
        }
    };

} // namespace cli2::programs
