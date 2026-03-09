#pragma once

/**
 * @file programs/Du.hpp
 * @brief Display filesystem disk usage.
 *
 * Synopsis:  du [-h]
 *   -h   human-readable sizes (K / M / G)
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Du : public Program
    {
        static constexpr size_t BLOCK_SIZE = 512u;

    public:
        Du() noexcept : Program("du", "Display filesystem disk usage") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        OptionList       getOptions()  const noexcept override;
        etl::string_view getSynopsis() const noexcept override;

    private:
        static void writeSize(OutputStream& out, size_t bytes, bool human);
    };

} // namespace cli2::programs
