#pragma once

/**
 * @file programs/Mkdir.hpp
 * @brief Create directories.
 *
 * Synopsis:  mkdir [-p] <dir> [dir...]
 *   -p   create intermediate directories as required
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Mkdir : public Program
    {
    public:
        Mkdir()  : Program("mkdir", "Create directories") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        OptionList       getOptions()  const  override;
        etl::string_view getSynopsis() const  override;
    };

} // namespace cli2::programs
