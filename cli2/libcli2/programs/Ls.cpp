#include "Ls.hpp"

#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/Info.hpp>
#include <libcli2/Getopt.hpp>

using namespace cli2;
using namespace cli2::programs;

OptionList Ls::getOptions() const 
{
    return {{{'l', false, "", "long listing format (type + size + name)"},
                {'a', false, "", "show hidden files (names starting with '.') "}}};
}

etl::string_view Ls::getSynopsis() const 
{
    return "ls [-l] [-a] [path...]";
}

int Ls::run(const Arguments& args, ProgramContext& ctx)
{
    if (not ctx.hasFilesystem())
    {
        ctx.error.write("ls: no filesystem available");
        ctx.error.newline();
        return 1;
    }

    bool longFormat    = false;
    bool showHidden = false;

    Getopt opt(args, "la");
    int c;
    while ((c = opt.next()) != -1)
    {
        if (c == 'l') 
            longFormat = true;

        if (c == 'a') 
            showHidden = true;
    }
    const int firstPath = opt.optind();

    if (firstPath >= static_cast<int>(args.size()))
    {
        listDir(ctx, ctx.cwd, longFormat, showHidden);
    }
    else
    {
        for (int i = firstPath; i < static_cast<int>(args.size()); ++i)
        {
            Path path;
            internal::PathUtils::resolve(ctx.cwd, args[i], path);
            if (static_cast<int>(args.size()) - firstPath > 1)
            {
                ctx.output.write(path);
                ctx.output.write(":");
                ctx.output.newline();
            }
            listDir(ctx, path, longFormat, showHidden);
        }
    }
    return 0;
}

void Ls::listDir(ProgramContext& ctx,
                    etl::string_view path,
                    bool longFormat,
                    bool showHidden) 
{
    auto* dir = ctx.getFilesystem().createDirectoryHandle(path);
    if (not dir or not dir->open())
    {
        ctx.error.write("ls: cannot access '");
        ctx.error.write(path);
        ctx.error.write("'");
        ctx.error.newline();
        return;
    }

    while (true)
    {
        auto entry = dir->read();

        if (not entry.has_value()) 
            break;

        if (not showHidden and not entry->name.empty() and entry->name[0] == '.') 
            continue;

        if (entry->name == "." or entry->name == "..")
            continue;    

        if (longFormat)
        {
            bool isDir = (entry->type == cli2::filesystem::Info::Type::DIRECTORY);
            ctx.output.putChar(isDir ? 'd' : '-');
            ctx.output.write("  ");
            printSize(ctx.output, entry->size);
            ctx.output.write("  ");
        }
        ctx.output.write(entry->name.c_str());

        if (entry->type == cli2::filesystem::Info::Type::DIRECTORY and not longFormat)
            ctx.output.putChar('/');

        ctx.output.newline();
    }
    dir->close();
}

void Ls::printSize(OutputStream& out, size_t sz) 
{
    char buf[12];
    uint8_t len = 0;
    size_t v = sz;

    if (v == 0) 
        buf[len++] = '0';
    else 
    {
        while (v) 
        {
            buf[len++] = static_cast<char>('0' + v % 10); 
            v /= 10; 
        }
    }

    for (uint8_t i = len; i < 8; ++i) 
        out.putChar(' ');

    for (int i = static_cast<int>(len) - 1; i >= 0; --i) 
        out.putChar(buf[i]);
}