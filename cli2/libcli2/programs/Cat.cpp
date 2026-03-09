/**
 * @file programs/Cat.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/programs/Cat.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/File.hpp>
#include <etl/array.h>
#include <etl/span.h>

namespace cli2::programs
{
    etl::string_view Cat::getSynopsis() const noexcept
    {
        return "cat [file...]";
    }

    int Cat::run(const Arguments& args, ProgramContext& ctx)
    {
        if (args.size() < 2)
        {
            if (ctx.hasInput())
            {
                auto& in = ctx.getInput();
                while (!in.empty())
                    ctx.output.putChar(in.getChar());
            }
            return 0;
        }

        if (!ctx.hasFilesystem())
        {
            ctx.error.write("cat: no filesystem available\r\n");
            return 1;
        }
        auto& fs = ctx.getFilesystem();

        int rc = 0;
        for (size_t i = 1; i < args.size(); ++i)
        {
            etl::string<Configuration::MAX_PATH_LENGTH> path;
            internal::PathUtils::resolve(ctx.cwd, args[i], path);

            auto* file = fs.createFileHandle(path);
            if (!file || !file->open(libcli2::filesystem::File::READ_ONLY))
            {
                ctx.error.write("cat: ");
                ctx.error.write(path);
                ctx.error.write(": cannot open\r\n");
                rc = 1;
                continue;
            }

            etl::array<uint8_t, 64> buf;
            while (file->tell() < file->getSize())
            {
                auto n = file->read(etl::span<uint8_t>(buf.data(), buf.size()));
                for (size_t j = 0; j < n; ++j)
                    ctx.output.putChar(static_cast<char>(buf[j]));
            }
            file->close();
        }
        return rc;
    }

} // namespace cli2::programs
