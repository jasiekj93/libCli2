/**
 * @file programs/Touch.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/programs/Touch.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/File.hpp>

namespace cli2::programs
{
    etl::string_view Touch::getSynopsis() const noexcept
    {
        return "touch <path> [path...]";
    }

    int Touch::run(const Arguments& args, ProgramContext& ctx)
    {
        if (args.size() < 2)
        {
            ctx.error.write("touch: missing file operand\r\n");
            return 1;
        }
        if (!ctx.hasFilesystem())
        {
            ctx.error.write("touch: no filesystem available\r\n");
            return 1;
        }
        auto& fs = ctx.getFilesystem();
        int rc = 0;

        for (size_t i = 1; i < args.size(); ++i)
        {
            etl::string<Configuration::MAX_PATH_LENGTH> path;
            internal::PathUtils::resolve(ctx.cwd, args[i], path);

            // If the file already exists, nothing to do
            if (fs.getInfo(path).has_value())
                continue;

            // Create an empty file
            auto* file = fs.createFileHandle(path);
            if (!file)
            {
                ctx.error.write("touch: cannot create '");
                ctx.error.write(path);
                ctx.error.write("'\r\n");
                rc = 1;
                continue;
            }

            using Flags = libcli2::filesystem::File::Flags;
            if (!file->open(Flags::WRITE_ONLY | Flags::CREATE))
            {
                ctx.error.write("touch: cannot create '");
                ctx.error.write(path);
                ctx.error.write("'\r\n");
                rc = 1;
            }
            else
            {
                file->close();
            }
        }
        return rc;
    }

} // namespace cli2::programs
