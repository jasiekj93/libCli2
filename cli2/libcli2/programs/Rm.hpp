#pragma once

/**
 * @file programs/Rm.hpp
 * @brief Remove files or directories.
 *
 * Synopsis:  rm [-r] [-f] <path> [path...]
 *   -r   remove directories and their contents recursively
 *   -f   suppress error messages for non-existent paths
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Rm : public Program
    {
    public:
        Rm()  : Program("rm", "Remove files or directories") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        OptionList       getOptions()  const  override;
        etl::string_view getSynopsis() const  override;

    private:
        static bool removeRecursive(ProgramContext& ctx, etl::string_view path);
    };

} // namespace cli2::programs
