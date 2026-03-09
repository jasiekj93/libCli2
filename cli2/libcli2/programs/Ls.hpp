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
        Ls() noexcept : Program("ls", "List directory contents") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        OptionList       getOptions()  const noexcept override;
        etl::string_view getSynopsis() const noexcept override;

    private:
        static void listDir(ProgramContext& ctx,
                            etl::string_view path,
                            bool longFmt,
                            bool showHidden) noexcept;

        static void printSize(OutputStream& out, size_t sz) noexcept;
    };

} // namespace cli2::programs
