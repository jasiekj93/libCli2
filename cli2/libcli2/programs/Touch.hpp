#pragma once

/**
 * @file programs/Touch.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Touch : public Program
    {
    public:
        Touch() noexcept : Program("touch", "Create files or update their existence") {}

        int              run(const Arguments& args, ProgramContext& ctx) override;
        etl::string_view getSynopsis() const noexcept override;
    };

} // namespace cli2::programs
