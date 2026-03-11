#pragma once

/**
 * @file programs/Crc32.hpp
 * @author Adrian Szczepanski
 * @date 11-03-2026
 *
 * Compute and print the CRC-32 checksum of each file.
 *
 * Usage:
 *   crc32 <file> [file...]
 *
 * Output format (one line per file):
 *   XXXXXXXX  <filename>
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Crc32 : public Program
    {
    public:
        Crc32() : Program("crc32", "Compute CRC-32 checksum of files") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        etl::string_view getSynopsis() const override;
    };

} // namespace cli2::programs
