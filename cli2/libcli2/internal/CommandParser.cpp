#include "CommandParser.hpp"

using namespace cli2::internal;

Pipeline CommandParser::parse(etl::string_view line) 
{
    Pipeline pipeline;

    if (line.empty()) 
        return pipeline;

    pipeline.stages.emplace_back();
    const char* pointer = line.data();
    const char* end = pointer + line.size();

    while (pointer < end && *pointer)
    {
        skipSpaces(pointer);

        if (not *pointer or pointer >= end) 
            break;

        if (*pointer == '|')
        {
            ++pointer;
            if (not pipeline.stages.back().empty() and not pipeline.stages.full())
                pipeline.stages.emplace_back();
            continue;
        }

        if (*pointer == '>')
        {
            ++pointer;
            Redirect::Mode mode = Redirect::Mode::WRITE;

            if (*pointer == '>') 
            { 
                ++pointer; 
                mode = Redirect::Mode::APPEND; 
            }

            skipSpaces(pointer);
            etl::string<Configuration::MAX_PATH_LENGTH> target;
            readToken(pointer, target);

            pipeline.redirect.mode = mode;
            pipeline.redirect.path = target;
            continue;
        }

        etl::string<Configuration::MAX_ARGUMENT_LENGTH> token;
        readToken(pointer, token);

        if (not token.empty() and not pipeline.stages.back().args.full())
            pipeline.stages.back().args.push_back(token);
    }

    // Remove trailing empty stages
    while (not pipeline.stages.empty() and pipeline.stages.back().empty())
        pipeline.stages.pop_back();

    return pipeline;
}

void CommandParser::skipSpaces(const char*& pointer) 
{
    while (*pointer == ' ' or *pointer == '\t') 
        ++pointer;
}

void CommandParser::readToken(const char*& pointer, etl::istring& out) 
{
    out.clear();
    while (*pointer and *pointer != ' ' and *pointer != '\t' and 
        *pointer != '|' and *pointer != '>')
    {
        if (*pointer == '"')
        {
            ++pointer;
            while (*pointer and *pointer != '"')
            {
                if (*pointer == '\\' and *(pointer + 1)) 
                    ++pointer;

                if (not out.full()) 
                    out += *pointer;

                ++pointer;
            }

            if (*pointer == '"') 
                ++pointer;
        }
        else if (*pointer == '\'')
        {
            ++pointer;
            while (*pointer and *pointer != '\'')
            {
                if (not out.full()) 
                    out += *pointer;

                ++pointer;
            }

            if (*pointer == '\'') 
                ++pointer;
        }
        else if (*pointer == '\\' and *(pointer + 1))
        {
            ++pointer;

            if (not out.full()) 
                out += *pointer;

            ++pointer;
        }
        else
        {
            if (not out.full()) 
                out += *pointer;

            ++pointer;
        }
    }
}