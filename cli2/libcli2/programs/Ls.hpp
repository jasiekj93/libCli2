#pragma once

/**
 * @file programs/Ls.hpp
 * @brief List directory contents.
 *
 * Synopsis:  ls [-l] [-a] [path...]
 *   -l   long listing (type flag + size + name)
 *   -a   show hidden files (names starting with '.')
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Ls : public Program
    {
    public:
        Ls()  : Program("ls", "List directory contents") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        OptionList       getOptions()  const  override;
        etl::string_view getSynopsis() const  override;

    private:
        static void listDir(ProgramContext& ctx,
                            etl::string_view path,
                            bool longFmt,
                            bool showHidden) ;

        static void printSize(OutputStream& out, size_t sz) ;
    };

} // namespace cli2::programs
