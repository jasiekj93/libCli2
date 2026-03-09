/**
 * @file CommandParser.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/internal/CommandParser.hpp>

namespace cli2::internal
{
    Pipeline CommandParser::parse(etl::string_view line) noexcept
    {
        Pipeline pl;
        if (line.empty()) return pl;

        pl.stages.emplace_back();
        const char* p = line.data();
        const char* end = p + line.size();

        while (p < end && *p)
        {
            skipSpaces(p);
            if (!*p || p >= end) break;

            if (*p == '|')
            {
                ++p;
                if (!pl.stages.back().empty() && !pl.stages.full())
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

        // Remove trailing empty stages
        while (!pl.stages.empty() && pl.stages.back().empty())
            pl.stages.pop_back();

        return pl;
    }

    void CommandParser::skipSpaces(const char*& p) noexcept
    {
        while (*p == ' ' || *p == '\t') ++p;
    }

    void CommandParser::readToken(const char*& p, etl::istring& out) noexcept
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

} // namespace cli2::internal
