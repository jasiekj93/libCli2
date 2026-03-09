/**
 * @file programs/Pwd.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/programs/Pwd.hpp>

namespace cli2::programs
{    etl::string_view Pwd::getSynopsis() const noexcept
    {
        return "pwd";
    }
    int Pwd::run(const Arguments& /*args*/, ProgramContext& ctx)
    {
        ctx.output.write(ctx.cwd);
        ctx.output.newline();
        return 0;
    }

} // namespace cli2::programs
