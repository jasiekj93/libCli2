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

#include <libcli2/Configuration.hpp>
#include <libcli2/Arguments.hpp>
#include <etl/vector.h>
#include <etl/string.h>
#include <cstring>

namespace cli2::internal
{
    // -----------------------------------------------------------------------
    // Stage: one command + its arguments  (args[0] is the program name)
    // -----------------------------------------------------------------------
    struct Stage
    {
        Arguments args;
        bool empty() const noexcept { return args.empty(); }
        const char* name() const noexcept
        { return args.empty() ? "" : args.front().c_str(); }
    };

    // -----------------------------------------------------------------------
    // Redirect descriptor
    // -----------------------------------------------------------------------
    enum class RedirectMode : uint8_t { NONE, WRITE, APPEND };

    struct Redirect
    {
        RedirectMode mode   = RedirectMode::NONE;
        etl::string<Configuration::MAX_PATH_LENGTH> path;

        bool active() const noexcept { return mode != RedirectMode::NONE; }
    };

    // -----------------------------------------------------------------------
    // Pipeline: up to MAX_PIPE_STAGES stages + one optional redirect
    // -----------------------------------------------------------------------
    struct Pipeline
    {
        etl::vector<Stage, Configuration::MAX_PIPE_STAGES> stages;
        Redirect redirect;

        bool empty() const noexcept { return stages.empty(); }
    };

    // -----------------------------------------------------------------------
    // CommandParser
    // -----------------------------------------------------------------------
    class CommandParser
    {
    public:
        static Pipeline parse(const char* line) noexcept
        {
            Pipeline pl;
            if (!line || *line == '\0') return pl;

            pl.stages.emplace_back();
            const char* p = line;

            while (*p)
            {
                skipSpaces(p);
                if (!*p) break;

                if (*p == '|')
                {
                    ++p;
                    if (!pl.stages.back().empty() &&
                        !pl.stages.full())
                        pl.stages.emplace_back();
                    continue;
                }

                if (*p == '>')
                {
                    ++p;
                    RedirectMode mode = RedirectMode::WRITE;
                    if (*p == '>') { ++p; mode = RedirectMode::APPEND; }
                    skipSpaces(p);
                    etl::string<Configuration::MAX_PATH_LENGTH> target;
                    readToken(p, target);
                    pl.redirect.mode = mode;
                    pl.redirect.path = target;
                    continue;
                }

                etl::string<Configuration::MAX_ARGUMENT_LENGTH> tok;
                readToken(p, tok);
                if (!tok.empty() && !pl.stages.back().args.full())
                    pl.stages.back().args.push_back(tok);
            }

            // Remove trailing empty stage
            while (!pl.stages.empty() && pl.stages.back().empty())
                pl.stages.pop_back();

            return pl;
        }

    private:
        static void skipSpaces(const char*& p) noexcept
        {
            while (*p == ' ' || *p == '\t') ++p;
        }

        static void readToken(const char*& p,
            etl::istring& out) noexcept
        {
            out.clear();
            while (*p && *p != ' ' && *p != '\t' && *p != '|' && *p != '>')
            {
                if (*p == '"')
                {
                    ++p;
                    while (*p && *p != '"')
                    {
                        if (*p == '\\' && *(p + 1)) ++p;
                        if (!out.full()) out += *p;
                        ++p;
                    }
                    if (*p == '"') ++p;
                }
                else if (*p == '\'')
                {
                    ++p;
                    while (*p && *p != '\'')
                    {
                        if (!out.full()) out += *p;
                        ++p;
                    }
                    if (*p == '\'') ++p;
                }
                else if (*p == '\\' && *(p + 1))
                {
                    ++p;
                    if (!out.full()) out += *p;
                    ++p;
                }
                else
                {
                    if (!out.full()) out += *p;
                    ++p;
                }
            }
        }
    };

} // namespace cli2::internal
