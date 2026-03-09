#pragma once

/**
 * @file Program.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/InputStream.hpp>
#include <libcli2/OutputStream.hpp>
#include <libcli2/Arguments.hpp>
#include <libcli2/Configuration.hpp>
#include <libcli2/filesystem/System.hpp>

#include <etl/string_view.h>
#include <etl/optional.h>
#include <etl/functional.h>
#include <etl/vector.h>

namespace cli2
{
    // -----------------------------------------------------------------------
    // Option descriptor – used by getOptions() and the man program
    // -----------------------------------------------------------------------
    struct OptionInfo
    {
        char             flag;         ///< short option character, e.g. 'l'
        bool             hasArg;       ///< whether the option takes an argument
        etl::string_view metavar;      ///< argument label in usage, e.g. "FILE"
        etl::string_view description;  ///< one-line description for man
    };

    using OptionList = etl::vector<OptionInfo, Configuration::MAX_OPTIONS>;

    // -----------------------------------------------------------------------
    // Runtime context passed to every program invocation
    // -----------------------------------------------------------------------
    struct ProgramContext
    {
        /// stdin – empty when not piped
        etl::optional<etl::reference_wrapper<InputStream>>                  input;
        OutputStream&                                                         output;
        OutputStream&                                                         error;
        /// filesystem – empty when not mounted / not available
        etl::optional<etl::reference_wrapper<libcli2::filesystem::System>>  fs;
        etl::string_view                                                      cwd;

        bool hasInput()      const noexcept { return input.has_value(); }
        bool hasFilesystem() const noexcept { return fs.has_value(); }

        InputStream& getInput() const noexcept
        { return input.value().get(); }

        libcli2::filesystem::System& getFilesystem() const noexcept
        { return fs.value().get(); }
    };

    // -----------------------------------------------------------------------
    // Abstract base for every CLI program
    // -----------------------------------------------------------------------
    class Program
    {
    public:
        explicit Program(etl::string_view name,
                         etl::string_view description = "") noexcept
            : name_(name), description_(description) {}

        virtual ~Program() = default;

        /**
         * @brief Execute the program.
         * @param args  Argument list; args[0] is the program name.
         * @param ctx   Runtime context (streams, filesystem, cwd).
         * @return      Exit code: 0 = success, non-zero = error.
         */
        virtual int run(const Arguments& args, ProgramContext& ctx) = 0;

        /**
         * @brief Return accepted options for documentation / man.
         *        Override in subclasses to describe flags.
         */
        virtual OptionList getOptions() const noexcept { return {}; }

        /**
         * @brief One-line synopsis shown by man, e.g. "ls [-l] [-a] [path...]".
         *        Override in subclasses.
         */
        virtual etl::string_view getSynopsis() const noexcept { return ""; }

        etl::string_view getName()        const noexcept { return name_; }
        etl::string_view getDescription() const noexcept { return description_; }

    protected:
        etl::string_view name_;
        etl::string_view description_;
    };

} // namespace cli2