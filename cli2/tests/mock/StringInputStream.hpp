#pragma once

/**
 * @file mock/StringInputStream.hpp
 * @brief Test double for cli2::InputStream backed by a fixed string.
 */

#include <cstring>

#include <etl/string_view.h>

#include <libcli2/InputStream.hpp>

namespace cli2::test
{
    class StringInputStream : public cli2::InputStream
    {
    public:
        StringInputStream() = default;

        explicit StringInputStream(etl::string_view data)
            : data(data.data()), len(data.size()), pos(0) {}

        void reset(etl::string_view d)
        {
            data = d.data();
            len  = d.size();
            pos  = 0;
        }

        bool empty() const override { return pos >= len; }

        char getChar() override
        {
            if (empty()) return '\0';
            return data[pos++];
        }

        char peek() const override
        {
            if (empty()) return '\0';
            return data[pos];
        }

    private:
        const char* data = nullptr;
        size_t      len  = 0;
        size_t      pos  = 0;
    };

} // namespace cli2::test
