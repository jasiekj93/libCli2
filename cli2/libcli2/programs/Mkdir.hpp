#pragma once

/**
 * @file programs/Mkdir.hpp
 * @brief Create directories.
 *
 * Synopsis:  mkdir [-p] <dir> [dir...]
 *   -p   create intermediate directories as required
 */

#include <libcli2/Program.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <cstring>

namespace cli2::programs
{
    class Mkdir : public Program
    {
    public:
        Mkdir() noexcept : Program("mkdir", "Create directories") {}

        int run(const Arguments& args, ProgramContext& ctx) override
        {
            if (!ctx.fs)
            {
                ctx.error.write("mkdir: no filesystem available\r\n");
                return 1;
            }
            if (args.size() < 2)
            {
                ctx.error.write("mkdir: missing operand\r\n");
                return 2;
            }

            bool parents  = false;
            int  firstArg = 1;

            for (int i = 1; i < static_cast<int>(args.size()); ++i)
            {
                if (args[i] == "-p") { parents = true; firstArg = i + 1; }
            }

            int rc = 0;
            for (int i = firstArg; i < static_cast<int>(args.size()); ++i)
            {
                char path[Configuration::MAX_PATH_LENGTH];
                internal::PathUtils::resolve(ctx.cwd, args[i].c_str(),
                                             path, sizeof(path));

                if (parents)
                {
                    // Create each component in turn
                    char tmp[Configuration::MAX_PATH_LENGTH];
                    ::strncpy(tmp, path, sizeof(tmp) - 1);
                    for (char* p = tmp + 1; *p; ++p)
                    {
                        if (*p == '/')
                        {
                            *p = '\0';
                            ctx.fs->mkdir(tmp); // ignore error (may already exist)
                            *p = '/';
                        }
                    }
                    ctx.fs->mkdir(tmp);
                }
                else
                {
                    if (!ctx.fs->mkdir(path))
                    {
                        ctx.error.write("mkdir: cannot create '");
                        ctx.error.write(path);
                        ctx.error.write("'\r\n");
                        rc = 1;
                    }
                }
            }
            return rc;
        }
    };

} // namespace cli2::programs
