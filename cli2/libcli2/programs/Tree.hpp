#pragma once

/**
 * @file programs/Tree.hpp
 * @brief Display directory tree.
 *
 * Synopsis:  tree [-a] [path]
 *   -a   include hidden entries (names starting with '.')
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Tree : public Program
    {
        static constexpr int MAX_DEPTH = 8;

    public:
        Tree() noexcept : Program("tree", "Display directory tree") {}

        int run(const Arguments& args, ProgramContext& ctx) override;

    private:
        static void walk(ProgramContext& ctx,
                         const char*    dirPath,
                         bool           showHidden,
                         int            depth,
                         char*          prefix,
                         size_t&        dirs,
                         size_t&        files) noexcept;
    };

} // namespace cli2::programs
