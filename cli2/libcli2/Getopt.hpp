#pragma once

/**
 * @file Getopt.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 *
 * POSIX-style option parser for embedded CLI programs.
 *
 * Usage example:
 * @code
 *   cli2::Getopt opt(args, "la");   // -l and -a flags
 *   int c;
 *   while ((c = opt.next()) != -1) {
 *       switch (c) {
 *           case 'l': longFmt = true; break;
 *           case 'a': showHidden = true; break;
 *           case '?': ctx.error.write("ls: unknown option\r\n"); break;
 *       }
 *   }
 *   // opt.optind() is now the index of the first non-option argument
 * @endcode
 *
 * Optstring format (same as POSIX getopt):
 *   "abc"  — flags -a, -b, -c (no arguments)
 *   "o:"   — option -o requires a value: -o value  or  -ovalue
 */

#include <libcli2/Arguments.hpp>
#include <etl/string_view.h>

namespace cli2
{
    class Getopt
    {
    public:
        /**
         * @param args       Argument list (args[0] is the program name).
         * @param optstring  Option characters; append ':' for options that take
         *                   an argument, e.g. "o:v" for -o <val> and -v.
         */
        Getopt(const Arguments& args, etl::string_view optstring) noexcept;

        /**
         * @brief Advance to the next option.
         * @return  Option character, -1 when done, '?' for unknown option,
         *          ':' when a required argument is missing.
         */
        int next() noexcept;

        /** Argument value for the last option (valid when option has ':').*/
        etl::string_view optarg() const noexcept { return optarg_; }

        /** Index of the first non-option argument after parsing. */
        int optind() const noexcept { return idx_; }

    private:
        const Arguments& args_;
        etl::string_view optstring_;
        int              idx_    = 1; ///< current argument index
        int              subidx_ = 0; ///< position within current -abc group
        etl::string_view optarg_;

        /** Returns index in optstring_ for flag c, or -1 if not found. */
        int findOpt(char c) const noexcept;
    };

} // namespace cli2
