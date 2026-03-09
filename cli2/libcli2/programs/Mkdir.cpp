/**
 * @file programs/Mkdir.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/programs/Mkdir.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <cstring>

namespace cli2::programs
{
    int Mkdir::run(const Arguments& args, ProgramContext& ctx)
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
            internal::PathUtils::resolve(ctx.cwd, args[i], path, sizeof(path));

            if (parents)
            {
                char tmp[Configuration::MAX_PATH_LENGTH];
                ::strncpy(tmp, path, sizeof(tmp) - 1);
                for (char* p = tmp + 1; *p; ++p)
                {
                    if (*p == '/')
                    {
                        *p = '\0';
                        ctx.fs->mkdir(tmp);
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

} // namespace cli2::programs
