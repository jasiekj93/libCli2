#pragma once

/**
 * @file programs/Wc.hpp
 * @author Adrian Szczepanski
 * @date 11-03-2026
 *
 * Count lines, words, and bytes in files (like coreutils wc).
 *
 * Usage:
 *   wc [-l] [-w] [-c] [file...]
 *
 * Flags:
 *   -l   print the line count
 *   -w   print the word count
 *   -c   print the byte count
 *
 * With no flags, prints all three counts.
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Wc : public Program
    {
    public:
        Wc() : Program("wc", "Print line, word, and byte counts") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        etl::string_view getSynopsis() const override;
        OptionList getOptions() const override;
    };

} // namespace cli2::programs
