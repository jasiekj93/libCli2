#pragma once

/**
 * @file programs/Tree.hpp
 * @brief Display directory tree.
 *
 * Synopsis:  tree [-a] [path]
 *   -a   include hidden entries (names starting with '.')
 */

#include <libcli2/Program.hpp>
#include <libcli2/Configuration.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/Info.hpp>
#include <etl/vector.h>
#include <etl/string.h>
#include <cstring>

namespace cli2::programs
{
    class Tree : public Program
    {
        static constexpr int MAX_DEPTH = 8;

    public:
        Tree() noexcept : Program("tree", "Display directory tree") {}

        int run(const Arguments& args, ProgramContext& ctx) override
        {
            if (!ctx.fs)
            {
                ctx.error.write("tree: no filesystem available\r\n");
                return 1;
            }

            bool        showHidden = false;
            const char* startPath  = nullptr;

            for (int i = 1; i < static_cast<int>(args.size()); ++i)
            {
                if (args[i] == "-a")  showHidden = true;
                else                  startPath   = args[i].c_str();
            }

            char resolved[Configuration::MAX_PATH_LENGTH];
            if (startPath)
                internal::PathUtils::resolve(ctx.cwd, startPath,
                                             resolved, sizeof(resolved));
            else
                ::strncpy(resolved, ctx.cwd, sizeof(resolved) - 1);

            ctx.output.write(resolved);
            ctx.output.write("\r\n");

            size_t dirs  = 0;
            size_t files = 0;

            // prefix[] encodes indent:  ' '=space, '|'=vertical bar continuation
            char prefix[MAX_DEPTH + 1] = {};
            ::memset(prefix, ' ', sizeof(prefix) - 1);

            walk(ctx, resolved, showHidden, 0, prefix, dirs, files);

            ctx.output.write("\r\n");
            ctx.output.writeUInt(dirs);  ctx.output.write(" director");
            ctx.output.write(dirs == 1 ? "y" : "ies");
            ctx.output.write(", ");
            ctx.output.writeUInt(files); ctx.output.write(" file");
            ctx.output.write(files != 1 ? "s\r\n" : "\r\n");
            return 0;
        }

    private:
        void walk(ProgramContext& ctx,
                  const char*    dirPath,
                  bool           showHidden,
                  int            depth,
                  char*          prefix,
                  size_t&        dirs,
                  size_t&        files)
        {
            if (depth >= MAX_DEPTH) return;

            auto dirHandle = ctx.fs->createDirectoryHandle(dirPath);
            if (!dirHandle) return;
            dirHandle->open();

            // Collect entries into a small fixed vector
            etl::vector<libcli2::filesystem::Info,
                        Configuration::MAX_DIR_ENTRIES> entries;

            while (auto info = dirHandle->read())
            {
                if (info->name == "." || info->name == "..") continue;
                if (!showHidden && !info->name.empty() && info->name[0] == '.')
                    continue;
                if (!entries.full())
                    entries.push_back(*info);
            }
            dirHandle->close();

            for (size_t i = 0; i < entries.size(); ++i)
            {
                const auto& entry   = entries[i];
                const bool  isLast  = (i + 1 == entries.size());
                const char* branch  = isLast ? "`-- " : "|-- ";

                // Print prefix guides
                for (int d = 0; d < depth; ++d)
                {
                    ctx.output.putChar(prefix[d]);
                    ctx.output.write("   ");
                }
                ctx.output.write(branch);
                ctx.output.write(entry.name.c_str());
                ctx.output.write("\r\n");

                if (entry.type == libcli2::filesystem::Info::Type::DIRECTORY)
                {
                    ++dirs;
                    char childPath[Configuration::MAX_PATH_LENGTH];
                    ::snprintf(childPath, sizeof(childPath), "%s/%s",
                               dirPath, entry.name.c_str());

                    // Update prefix for this depth level
                    char saved = prefix[depth];
                    prefix[depth] = isLast ? ' ' : '|';
                    walk(ctx, childPath, showHidden, depth + 1, prefix, dirs, files);
                    prefix[depth] = saved;
                }
                else
                {
                    ++files;
                }
            }
        }
    };

} // namespace cli2::programs
