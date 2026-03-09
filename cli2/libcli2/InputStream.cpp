#include "InputStream.hpp"

using namespace cli2;

size_t InputStream::read(etl::span<char> buffer) 
{
    size_t n = 0;

    while (n < buffer.size() and not empty())
        buffer[n++] = getChar();

    return n;
}

size_t InputStream::readLine(etl::span<char> buffer) 
{
    size_t n = 0;
    while (n < buffer.size() - 1 and not empty())
    {
        char c = getChar();

        if (c == '\n' or c == '\r') 
            break;

        buffer[n++] = c;
    }

    buffer[n] = '\0';
    return n;
}


namespace cli2
{
    InputStream& operator>>(InputStream& stream, char& c)
    {
        if (not stream.empty()) 
            c = stream.getChar();

        return stream;
    }

    InputStream& operator>>(InputStream& stream, etl::istring& string)
    {
        string.clear();

        // Skip leading whitespace
        while (not stream.empty())
        {
            char c = stream.getChar();
            if (c != ' ' and c != '\t' and c != '\n' and c != '\r')
            {
                if (not string.full()) string += c;
                break;
            }
        }
        // Read until whitespace or end
        while (not stream.empty())
        {
            char c = stream.getChar();
            if (c == ' ' or c == '\t' or c == '\n' or c == '\r') break;
            if (not string.full()) string += c;
        }
        return stream;
    }

    InputStream& ws(InputStream& stream)
    {
        while (not stream.empty())
        {
            char c = stream.peek();
            if (c == ' ' or c == '\t' or c == '\n' or c == '\r')
                stream.getChar();
            else
                break;
        }
        return stream;
    }

    inline InputStream& operator>>(InputStream& stream, InputStream& (*manip)(InputStream&))
    { 
        return manip(stream); 
    }
} // namespace cli2
