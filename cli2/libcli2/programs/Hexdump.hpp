#pragma once

/**
 * @file programs/Hexdump.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Hexdump : public Program
    {
    public:
        Hexdump() noexcept : Program("hexdump", "Display file contents in hexadecimal") {}

        int              run(const Arguments& args, ProgramContext& ctx) override;
        etl::string_view getSynopsis() const noexcept override;
    };

} // namespace cli2::programs
