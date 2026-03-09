/**
 * @file Getopt.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/Getopt.hpp>

namespace cli2
{
    Getopt::Getopt(const Arguments& args, etl::string_view optstring) noexcept
        : args_(args), optstring_(optstring)
    {}

    int Getopt::next() noexcept
    {
        optarg_ = {};

        while (idx_ < static_cast<int>(args_.size()))
        {
            const auto& arg = args_[idx_];

            // Start of a new argument token
            if (subidx_ == 0)
            {
                // Not an option: stop here
                if (arg.empty() || arg[0] != '-') return -1;
                // "--" marks explicit end of options
                if (arg == "--") { ++idx_; return -1; }
                // Single '-' is a non-option operand (e.g. stdin placeholder)
                if (arg.size() == 1) return -1;
                subidx_ = 1; // skip leading '-'
            }

            // Consumed all chars in this token
            if (subidx_ >= static_cast<int>(arg.size()))
            {
                ++idx_; subidx_ = 0; continue;
            }

            char c = arg[subidx_];
            ++subidx_;

            int pos = findOpt(c);
            if (pos < 0)
            {
                // Unknown option – move on but report it
                if (subidx_ >= static_cast<int>(arg.size()))
                { ++idx_; subidx_ = 0; }
                return '?';
            }

            bool needsArg = (pos + 1 < static_cast<int>(optstring_.size()) &&
                             optstring_[pos + 1] == ':');

            if (!needsArg)
            {
                // Flag without argument
                if (subidx_ >= static_cast<int>(arg.size()))
                { ++idx_; subidx_ = 0; }
                return c;
            }

            // Option requires an argument
            if (subidx_ < static_cast<int>(arg.size()))
            {
                // Argument is attached: -oVALUE
                optarg_ = etl::string_view(arg.c_str() + subidx_,
                                           arg.size() - subidx_);
            }
            else
            {
                // Argument is next token: -o VALUE
                ++idx_; subidx_ = 0;
                if (idx_ >= static_cast<int>(args_.size())) return ':'; // missing
                optarg_ = etl::string_view(args_[idx_].c_str(),
                                           args_[idx_].size());
                ++idx_;
                return c;
            }
            ++idx_; subidx_ = 0;
            return c;
        }
        return -1;
    }

    int Getopt::findOpt(char c) const noexcept
    {
        for (int i = 0; i < static_cast<int>(optstring_.size()); ++i)
        {
            if (optstring_[i] == ':') continue;
            if (optstring_[i] == c)  return i;
        }
        return -1;
    }

} // namespace cli2
