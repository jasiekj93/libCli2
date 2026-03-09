/**
 * @file programs/Ls.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/programs/Ls.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/Info.hpp>
#include <libcli2/Getopt.hpp>

namespace cli2::programs
{
    OptionList Ls::getOptions() const noexcept
    {
        return {{{'l', false, "", "long listing format (type + size + name)"},
                 {'a', false, "", "show hidden files (names starting with '.') "}}};
    }

    etl::string_view Ls::getSynopsis() const noexcept
    {
        return "ls [-l] [-a] [path...]";
    }

    int Ls::run(const Arguments& args, ProgramContext& ctx)
    {
        if (!ctx.hasFilesystem())
        {
            ctx.error.write("ls: no filesystem available\r\n");
            return 1;
        }

        bool longFmt    = false;
        bool showHidden = false;

        Getopt opt(args, "la");
        int c;
        while ((c = opt.next()) != -1)
        {
            if (c == 'l') longFmt    = true;
            if (c == 'a') showHidden = true;
        }
        const int firstPath = opt.optind();

        if (firstPath >= static_cast<int>(args.size()))
        {
            listDir(ctx, ctx.cwd, longFmt, showHidden);
        }
        else
        {
            for (int i = firstPath; i < static_cast<int>(args.size()); ++i)
            {
                etl::string<Configuration::MAX_PATH_LENGTH> path;
                internal::PathUtils::resolve(ctx.cwd, args[i], path);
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
        auto* dir = ctx.getFilesystem().createDirectoryHandle(path);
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
