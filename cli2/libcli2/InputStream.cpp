/**
 * @file InputStream.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/InputStream.hpp>

namespace cli2
{
    size_t InputStream::read(char* buf, size_t maxLen) noexcept
    {
        size_t n = 0;
        while (n < maxLen && !empty())
            buf[n++] = getChar();
        return n;
    }

    size_t InputStream::readLine(char* buf, size_t maxLen) noexcept
    {
        size_t n = 0;
        while (n < maxLen - 1 && !empty())
        {
            char c = getChar();
            if (c == '\n' || c == '\r') break;
            buf[n++] = c;
        }
        buf[n] = '\0';
        return n;
    }

} // namespace cli2
