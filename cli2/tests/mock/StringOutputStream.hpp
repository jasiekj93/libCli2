#pragma once

/**
 * @file mock/StringOutputStream.hpp
 * @brief Test double for cli2::OutputStream that accumulates all output
 *        into an etl::string<N>.
 */

#include <etl/string.h>

#include <libcli2/OutputStream.hpp>

namespace cli2::test
{
    template<size_t N = 512>
    class StringOutputStream : public cli2::OutputStream
    {
    public:
        void putChar(char c) override
        {
            if (not buffer.full())
                buffer += c;
        }

        void clear() { buffer.clear(); }

        const char* str()       const { return buffer.c_str(); }
        size_t      size()      const { return buffer.size(); }
        bool        empty()     const { return buffer.empty(); }

        bool contains(const char* sub) const
        {
            return ::strstr(buffer.c_str(), sub) != nullptr;
        }

    private:
        etl::string<N> buffer;
    };

} // namespace cli2::test
