#pragma once

/**
 * @file CommandParser.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 *
 * Tokenises a raw input line into a Pipeline descriptor.
 *
 * Supported syntax:
 *   cmd1 arg1 "arg with spaces" | cmd2 arg1 > out.txt
 *   cmd1 | cmd2 >> out.txt       (append redirect)
 *
 * Meta-characters:
 *   |     pipe: connect stdout of left to stdin of right
 *   >     redirect stdout to file (truncate)
 *   >>    redirect stdout to file (append)
 *   "…"   double-quoted argument (spaces allowed inside; \" escapes quote)
 *   '…'   single-quoted argument (no escape processing)
 *   \     escape next character (outside quotes)
 */

#include <cstring>

#include <etl/vector.h>
#include <etl/string.h>

#include <libcli2/Configuration.hpp>
#include <libcli2/Arguments.hpp>

namespace cli2::internal
{
    /**
     * @brief Stage: one command + its arguments  (args[0] is the program name)
     * 
     */
    struct Stage
    {
        Arguments args;
        inline bool empty() const { return args.empty(); }
        inline const char* name() const 
        { return args.empty() ? "" : args.front().c_str(); }
    };

    struct Redirect
    {
        enum class Mode : uint8_t 
        { 
            NONE, 
            WRITE, 
            APPEND 
        };

        Mode mode = Mode::NONE;
        etl::string<Configuration::MAX_PATH_LENGTH> path;

        bool active() const { return mode != Mode::NONE; }
    };

    /**
     * @brief Pipeline: up to MAX_PIPE_STAGES stages + one optional redirect
     * 
     */
    struct Pipeline
    {
        etl::vector<Stage, Configuration::MAX_PIPE_STAGES> stages;
        Redirect redirect;

        bool empty() const  { return stages.empty(); }
    };

    class CommandParser
    {
    public:
        static Pipeline parse(etl::string_view line);

    private:
        static void skipSpaces(const char*& );
        static void readToken(const char*&, etl::istring& out);
    };

} // namespace cli2::internal
