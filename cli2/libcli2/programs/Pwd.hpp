#pragma once

/**
 * @file programs/Pwd.hpp
 * @brief Print the current working directory.
 *
 * Synopsis:  pwd
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Pwd : public Program
    {
    public:
        Pwd() noexcept : Program("pwd", "Print working directory") {}

        int run(const Arguments& /*args*/, ProgramContext& ctx) override
        {
            ctx.output.write(ctx.cwd);
            ctx.output.newline();
            return 0;
        }
    };

} // namespace cli2::programs
