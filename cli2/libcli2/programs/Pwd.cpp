#include "Pwd.hpp"

using namespace cli2::programs;
    
etl::string_view Pwd::getSynopsis() const 
{
    return "pwd";
}
int Pwd::run(const Arguments& /*args*/, ProgramContext& ctx)
{
    ctx.output.write(ctx.cwd);
    ctx.output.newline();
    return 0;
}
