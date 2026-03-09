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
        Tree()  : Program("tree", "Display directory tree") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        OptionList       getOptions()  const  override;
        etl::string_view getSynopsis() const  override;

    private:
        static void walk(ProgramContext& ctx,
                         etl::string_view dirPath,
                         bool             showHidden,
                         int              depth,
                         char*            prefix,
                         size_t&          dirs,
                         size_t&          files) ;
    };

} // namespace cli2::programs
