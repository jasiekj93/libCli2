#pragma once

/**
 * @file programs/Format.hpp
 * @author Adrian Szczepanski
 * @date 11-03-2026
 *
 * Format the filesystem.
 *
 * Usage:
 *   format -y      — format the filesystem (requires -y confirmation flag)
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Format : public Program
    {
    public:
        Format() : Program("format", "Format the filesystem") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        etl::string_view getSynopsis() const override;
        OptionList getOptions() const override;
    };

} // namespace cli2::programs
