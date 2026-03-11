#pragma once

/**
 * @file programs/Cp.hpp
 * @author Adrian Szczepanski
 * @date 11-03-2026
 *
 * Copy files (like coreutils cp).
 *
 * Usage:
 *   cp [-r] <source> <dest>
 *   cp [-r] <source>... <dir>
 *
 * Flags:
 *   -r   copy directories recursively
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Cp : public Program
    {
    public:
        Cp() : Program("cp", "Copy files") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        etl::string_view getSynopsis() const override;
        OptionList getOptions() const override;
    };

} // namespace cli2::programs
