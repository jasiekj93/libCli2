#pragma once

/**
 * @file programs/Truncate.hpp
 * @author Adrian Szczepanski
 * @date 11-03-2026
 *
 * Shrink or extend a file to a specified size.
 *
 * Usage:
 *   truncate -s <size> <file> [file...]
 *
 * Flags:
 *   -s <size>   set or adjust file size (bytes, plain integer)
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Truncate : public Program
    {
    public:
        Truncate() : Program("truncate", "Shrink or extend the size of a file") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        etl::string_view getSynopsis() const override;
        OptionList getOptions() const override;
    };

} // namespace cli2::programs
