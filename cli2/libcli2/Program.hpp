#pragma once

/**
 * @file Program.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/InputStream.hpp>
#include <libcli2/OutputStream.hpp>
#include <libcli2/Arguments.hpp>
#include <libcli2/filesystem/System.hpp>
#include <etl/string_view.h>

namespace cli2
{
    /**
     * @brief Runtime context passed to every program invocation.
     */
    struct ProgramContext
    {
        InputStream*            input;   ///< stdin  – nullptr if not piped
        OutputStream&           output;  ///< stdout
        OutputStream&           error;   ///< stderr (usually the terminal stream)
        libcli2::filesystem::System* fs; ///< filesystem – nullptr if not mounted
        etl::string_view        cwd;     ///< current working directory (absolute)
    };

    /**
     * @brief Abstract base for every CLI program.
     *
     * Inherit from this and implement run().  Register your program with
     * TerminalImpl::addProgram().
     */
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

        etl::string_view getName()        const noexcept { return name_; }
        etl::string_view getDescription() const noexcept { return description_; }

    protected:
        etl::string_view name_;
        etl::string_view description_;
    };

} // namespace cli2