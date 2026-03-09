/**
 * @file programs/Ls.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/programs/Ls.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/Info.hpp>

namespace cli2::programs
{
    int Ls::run(const Arguments& args, ProgramContext& ctx)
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
                internal::PathUtils::resolve(ctx.cwd, args[i], path, sizeof(path));
                if (static_cast<int>(args.size()) - firstPath > 1)
                {
                    ctx.output.write(path);
                    ctx.output.write(":\r\n");
                }
                listDir(ctx, path, longFmt, showHidden);
            }
        }
        return 0;
    }

    void Ls::listDir(ProgramContext& ctx,
                     etl::string_view path,
                     bool             longFmt,
                     bool             showHidden) noexcept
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

            if (!showHidden && !entry->name.empty() && entry->name[0] == '.') continue;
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

    void Ls::printSize(OutputStream& out, size_t sz) noexcept
    {
        char buf[12];
        uint8_t len = 0;
        size_t v = sz;
        if (v == 0) buf[len++] = '0';
        else while (v) { buf[len++] = static_cast<char>('0' + v % 10); v /= 10; }

        for (uint8_t i = len; i < 8; ++i) out.putChar(' ');
        for (int i = static_cast<int>(len) - 1; i >= 0; --i) out.putChar(buf[i]);
    }

} // namespace cli2::programs
