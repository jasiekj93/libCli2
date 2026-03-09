/**
 * @file programs/Rmdir.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/programs/Rmdir.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/Info.hpp>

namespace cli2::programs
{
    etl::string_view Rmdir::getSynopsis() const noexcept
    {
        return "rmdir <dir> [dir...]";
    }

    int Rmdir::run(const Arguments& args, ProgramContext& ctx)
    {
        if (!ctx.hasFilesystem())
        {
            ctx.error.write("rmdir: no filesystem available\r\n");
            return 1;
        }
        if (args.size() < 2)
        {
            ctx.error.write("rmdir: missing operand\r\n");
            return 2;
        }
        auto& fs = ctx.getFilesystem();

        int rc = 0;
        for (int i = 1; i < static_cast<int>(args.size()); ++i)
        {
            etl::string<Configuration::MAX_PATH_LENGTH> path;
            internal::PathUtils::resolve(ctx.cwd, args[i], path);

            auto info = fs.getInfo(path);
            if (!info.has_value())
            {
                ctx.error.write("rmdir: failed to remove '");
                ctx.error.write(path);
                ctx.error.write("': No such file or directory\r\n");
                rc = 1;
                continue;
            }

            if (info->type != libcli2::filesystem::Info::Type::DIRECTORY)
            {
                ctx.error.write("rmdir: failed to remove '");
                ctx.error.write(path);
                ctx.error.write("': Not a directory\r\n");
                rc = 1;
                continue;
            }

            if (!fs.remove(path))
            {
                ctx.error.write("rmdir: failed to remove '");
                ctx.error.write(path);
                ctx.error.write("': Directory not empty\r\n");
                rc = 1;
            }
        }
        return rc;
    }

} // namespace cli2::programs
