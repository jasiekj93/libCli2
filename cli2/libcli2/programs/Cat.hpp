#pragma once

/**
 * @file programs/Cat.hpp
 * @brief Concatenate and print file(s), or pass stdin through.
 *
 * Synopsis:  cat [file...]
 *
 * Without arguments reads from stdin (useful as a pipe stage).
 */

#include <libcli2/Program.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/System.hpp>

namespace cli2::programs
{
    class Cat : public Program
    {
    public:
        Cat() noexcept : Program("cat", "Concatenate and print files") {}

        int run(const Arguments& args, ProgramContext& ctx) override
        {
            if (args.size() < 2)
            {
                // No file arguments – pass stdin through
                if (ctx.input)
                    while (!ctx.input->empty())
                        ctx.output.putChar(ctx.input->getChar());
                return 0;
            }

            if (!ctx.fs)
            {
                ctx.error.write("cat: no filesystem available\r\n");
                return 1;
            }

            int rc = 0;
            for (size_t i = 1; i < args.size(); ++i)
            {
                char path[Configuration::MAX_PATH_LENGTH];
                internal::PathUtils::resolve(ctx.cwd, args[i].c_str(),
                                             path, sizeof(path));

                auto* file = ctx.fs->createFileHandle(path);
                if (!file || !file->open(libcli2::filesystem::File::READ_ONLY))
                {
                    ctx.error.write("cat: ");
                    ctx.error.write(path);
                    ctx.error.write(": cannot open\r\n");
                    rc = 1;
                    continue;
                }

                uint8_t buf[64];
                while (file->tell() < file->getSize())
                {
                    auto n = file->read(etl::span<uint8_t>(buf, sizeof(buf)));
                    for (size_t j = 0; j < n; ++j)
                        ctx.output.putChar(static_cast<char>(buf[j]));
                }
                file->close();
            }
            return rc;
        }
    };

} // namespace cli2::programs
