#pragma once

/**
 * @file programs/Ls.hpp
 * @brief List directory contents.
 *
 * Synopsis:  ls [-l] [-a] [path...]
 *   -l   long listing (type flag + size + name)
 *   -a   show hidden files (names starting with '.')
 */

#include <libcli2/Program.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/System.hpp>
#include <libcli2/filesystem/Directory.hpp>
#include <etl/vector.h>
#include <cstring>

namespace cli2::programs
{
    class Ls : public Program
    {
    public:
        Ls() noexcept : Program("ls", "List directory contents") {}

        int run(const Arguments& args, ProgramContext& ctx) override
        {
            if (!ctx.fs)
            {
                ctx.error.write("ls: no filesystem available\r\n");
                return 1;
            }

            bool longFmt    = false;
            bool showHidden = false;
            int  firstPath  = 1;

            for (int i = 1; i < static_cast<int>(args.size()); ++i)
            {
                if (args[i][0] == '-')
                {
                    const char* f = args[i].c_str() + 1;
                    while (*f)
                    {
                        if (*f == 'l') longFmt    = true;
                        if (*f == 'a') showHidden = true;
                        ++f;
                    }
                    firstPath = i + 1;
                }
            }

            if (firstPath >= static_cast<int>(args.size()))
            {
                listDir(ctx, ctx.cwd, longFmt, showHidden);
            }
            else
            {
                for (int i = firstPath; i < static_cast<int>(args.size()); ++i)
                {
                    char path[Configuration::MAX_PATH_LENGTH];
                    internal::PathUtils::resolve(ctx.cwd, args[i].c_str(),
                                                 path, sizeof(path));
                    if (args.size() > 2)
                    {
                        ctx.output.write(path);
                        ctx.output.write(":\r\n");
                    }
                    listDir(ctx, path, longFmt, showHidden);
                }
            }
            return 0;
        }

    private:
        static void listDir(ProgramContext& ctx,
                            const char*     path,
                            bool            longFmt,
                            bool            showHidden) noexcept
        {
            auto* dir = ctx.fs->createDirectoryHandle(path);
            if (!dir || !dir->open())
            {
                ctx.error.write("ls: cannot access '");
                ctx.error.write(path);
                ctx.error.write("'\r\n");
                return;
            }

            while (true)
            {
                auto entry = dir->read();
                if (!entry.has_value()) break;

                if (!showHidden && entry->name[0] == '.') continue;
                if (entry->name == "." || entry->name == "..") continue;

                if (longFmt)
                {
                    bool isDir = (entry->type == libcli2::filesystem::Info::Type::DIRECTORY);
                    ctx.output.putChar(isDir ? 'd' : '-');
                    ctx.output.write("  ");
                    printSize(ctx.output, entry->size);
                    ctx.output.write("  ");
                }
                ctx.output.write(entry->name.c_str());
                if (entry->type == libcli2::filesystem::Info::Type::DIRECTORY && !longFmt)
                    ctx.output.putChar('/');
                ctx.output.write("\r\n");
            }
            dir->close();
        }

        static void printSize(OutputStream& out, size_t sz) noexcept
        {
            // Right-aligned in 8 characters
            char buf[12];
            uint8_t len = 0;
            size_t v = sz;
            if (v == 0) buf[len++] = '0';
            else while (v) { buf[len++] = static_cast<char>('0' + v % 10); v /= 10; }

            // Pad
            for (uint8_t i = len; i < 8; ++i) out.putChar(' ');
            for (int i = len - 1; i >= 0; --i) out.putChar(buf[i]);
        }
    };

} // namespace cli2::programs
