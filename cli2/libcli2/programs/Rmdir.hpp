#pragma once

/**
 * @file programs/Rmdir.hpp
 * @brief Remove empty directories.
 *
 * Synopsis:  rmdir <dir> [dir...]
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Rmdir : public Program
    {
    public:
        Rmdir() noexcept : Program("rmdir", "Remove empty directories") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        etl::string_view getSynopsis() const noexcept override;
    };

} // namespace cli2::programs
