#pragma once

/**
 * @file programs/Echo.hpp
 * @brief Print arguments to stdout.
 *
 * Synopsis:  echo [-n] [text...]
 *   -n   do not append a newline
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Echo : public Program
    {
    public:
        Echo() noexcept : Program("echo", "Print arguments to stdout") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        OptionList       getOptions()  const noexcept override;
        etl::string_view getSynopsis() const noexcept override;
    };

} // namespace cli2::programs
