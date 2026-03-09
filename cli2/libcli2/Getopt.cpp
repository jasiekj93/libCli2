#include "Getopt.hpp"

using namespace cli2;

Getopt::Getopt(const Arguments& args, etl::string_view optstring) 
    : args(args)
    , optstring(optstring)
{
}

int Getopt::next() 
{
    optarg = {};

    while (index < static_cast<int>(args.size()))
    {
        const auto& arg = args[index];

        // Start of a new argument token
        if (subindex == 0)
        {
            // Not an option: stop here
            if (arg.empty() or arg[0] != '-') 
                return -1;

            // "--" marks explicit end of options
            if (arg == "--") 
            { 
                ++index; 
                return -1; 
            }

            // Single '-' is a non-option operand (e.g. stdin placeholder)
            if (arg.size() == 1) 
                return -1;

            subindex = 1; // skip leading '-'
        }

        // Consumed all chars in this token
        if (subindex >= static_cast<int>(arg.size()))
        {
            ++index; 
            subindex = 0; 
            continue;
        }

        char c = arg[subindex];
        ++subindex;

        int pos = findOpt(c);
        if (pos < 0)
        {
            // Unknown option – move on but report it
            if (subindex >= static_cast<int>(arg.size()))
            { 
                ++index; 
                subindex = 0; 
            }

            return '?';
        }

        bool needsArg = (pos + 1 < static_cast<int>(optstring.size()) and 
                            optstring[pos + 1] == ':');

        if (not needsArg)
        {
            // Flag without argument
            if (subindex >= static_cast<int>(arg.size()))
            { 
                ++index; 
                subindex = 0; 
            }

            return c;
        }

        // Option requires an argument
        if (subindex < static_cast<int>(arg.size()))
        {
            // Argument is attached: -oVALUE
            optarg = etl::string_view(arg.c_str() + subindex,
                                        arg.size() - subindex);
        }
        else
        {
            // Argument is next token: -o VALUE
            ++index; 
            subindex = 0;

            if (index >= static_cast<int>(args.size())) 
                return ':'; // missing

            optarg = etl::string_view(args[index].c_str(),
                                        args[index].size());
            ++index;
            return c;
        }

        ++index; 
        subindex = 0;
        return c;
    }

    return -1;
}

int Getopt::findOpt(char c) const 
{
    for (int i = 0; i < static_cast<int>(optstring.size()); ++i)
    {
        if (optstring[i] == ':') 
            continue;

        if (optstring[i] == c)  
            return i;
    }

    return -1;
}
