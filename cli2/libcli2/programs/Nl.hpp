#pragma once

/**
 * @file programs/Nl.hpp
 * @author Adrian Szczepanski
 * @date 11-03-2026
 *
 * Number lines of files (like coreutils nl).
 *
 * Usage:
 *   nl [-b a] [file...]
 *
 * Flags:
 *   -b a   number all lines (default; currently the only supported style)
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Nl : public Program
    {
    public:
        Nl() : Program("nl", "Number lines of files") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        etl::string_view getSynopsis() const override;
        OptionList getOptions() const override;
    };

} // namespace cli2::programs
