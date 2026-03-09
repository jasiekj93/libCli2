/**
 * @file programs/Tree.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/programs/Tree.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/Info.hpp>
#include <libcli2/OutputStream.hpp>
#include <libcli2/Getopt.hpp>

#include <etl/vector.h>
#include <cstring>

namespace cli2::programs
{
    OptionList Tree::getOptions() const noexcept
    {
        return {{{'a', false, "", "show hidden files"}}};
    }

    etl::string_view Tree::getSynopsis() const noexcept
    {
        return "tree [-a] [path]";
    }

    int Tree::run(const Arguments& args, ProgramContext& ctx)
    {
        if (!ctx.hasFilesystem())
        {
            ctx.error.write("tree: no filesystem available\r\n");
            return 1;
        }

        bool showHidden = false;

        Getopt opt(args, "a");
        int c;
        while ((c = opt.next()) != -1)
        {
            if (c == 'a') showHidden = true;
        }
        const int firstArg = opt.optind();

        etl::string<Configuration::MAX_PATH_LENGTH> startPath;

        if (firstArg < static_cast<int>(args.size()))
        {
            internal::PathUtils::resolve(ctx.cwd, args[firstArg], startPath);
        }
        else
        {
            startPath.assign(ctx.cwd.data(), ctx.cwd.size());
        }

        ctx.output.write(startPath);
        ctx.output.write("\r\n");

        char   prefix[MAX_DEPTH * 4 + 1] = {};
        size_t dirs  = 0;
        size_t files = 0;

        walk(ctx, startPath, showHidden, 0, prefix, dirs, files);

        ctx.output << (uint64_t)dirs;
        ctx.output.write(dirs == 1 ? " directory, " : " directories, ");
        ctx.output << (uint64_t)files;
        ctx.output.write(files == 1 ? " file\r\n" : " files\r\n");

        return 0;
    }

    void Tree::walk(ProgramContext&      ctx,
                    etl::string_view     dirPath,
                    bool                 showHidden,
                    int                  depth,
                    char*                prefix,
                    size_t&              dirs,
                    size_t&              files) noexcept
    {
        if (depth >= MAX_DEPTH) return;

        auto& fs  = ctx.getFilesystem();
        auto* dir = fs.createDirectoryHandle(dirPath);
        if (!dir || !dir->open()) return;

        etl::vector<libcli2::filesystem::Info, Configuration::MAX_DIR_ENTRIES> entries;

        while (true)
        {
            auto entry = dir->read();
            if (!entry.has_value()) break;
            if (entry->name == "." || entry->name == "..") continue;
            if (!showHidden && !entry->name.empty() && entry->name[0] == '.') continue;
            if (!entries.full()) entries.push_back(*entry);
        }
        dir->close();

        size_t prefixLen = ::strlen(prefix);

        for (size_t i = 0; i < entries.size(); ++i)
        {
            bool isLast = (i == entries.size() - 1u);
            bool isDir  = (entries[i].type == libcli2::filesystem::Info::Type::DIRECTORY);

            ctx.output.write(prefix);
            ctx.output.write(isLast ? "`-- " : "|-- ");
            ctx.output.write(entries[i].name.c_str());
            if (isDir) ctx.output.putChar('/');
            ctx.output.write("\r\n");

            if (isDir)
            {
                ++dirs;
                etl::string<Configuration::MAX_PATH_LENGTH> child;
                child.assign(dirPath.data(), dirPath.size());
                child += '/';
                child += entries[i].name.c_str();

                // Extend prefix
                const char* ext = isLast ? "    " : "|   ";
                ::strncpy(prefix + prefixLen, ext, 4);
                prefix[prefixLen + 4] = '\0';

                walk(ctx, child, showHidden, depth + 1, prefix, dirs, files);

                // Restore prefix
                prefix[prefixLen] = '\0';
            }
            else
            {
                ++files;
            }
        }
    }

} // namespace cli2::programs

