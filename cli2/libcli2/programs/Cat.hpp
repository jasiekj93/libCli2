#pragma once

/**
 * @file programs/Cat.hpp
 * @brief Concatenate and print file(s), or pass stdin through.
 *
 * Synopsis:  cat [file...]
 *
 * Without arguments reads from stdin (useful as a pipe stage).
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Cat : public Program
    {
    public:
        Cat() noexcept : Program("cat", "Concatenate and print files") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        etl::string_view getSynopsis() const noexcept override;
    };

} // namespace cli2::programs
