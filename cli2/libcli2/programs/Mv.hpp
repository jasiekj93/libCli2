#pragma once

/**
 * @file programs/Mv.hpp
 * @author Adrian Szczepanski
 * @date 11-03-2026
 *
 * Move (rename) files (like coreutils mv).
 *
 * Usage:
 *   mv <source> <dest>
 *   mv <source>... <dir>
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Mv : public Program
    {
    public:
        Mv() : Program("mv", "Move (rename) files") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        etl::string_view getSynopsis() const override;
    };

} // namespace cli2::programs
