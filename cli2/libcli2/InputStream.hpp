#pragma once

/**
 * @file InputStream.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <cstddef>
#include <etl/string.h>

namespace cli2
{
    /**
     * @brief Abstract byte source.
     *
     * Concrete classes must implement empty() and getChar().
     * All other helpers are built on top of these two.
     */
    class InputStream
    {
    public:
        virtual ~InputStream() = default;

        /// Returns true when no bytes are available.
        virtual bool empty() const = 0;

        /// Consume and return the next byte.  Behaviour is undefined when
        /// empty() returns true.
        virtual char getChar() = 0;

        /// Return the next byte without consuming it.  Behaviour is undefined
        /// when empty() returns true.
        virtual char peek() const = 0;

        // ------------------------------------------------------------------ helpers

        /**
         * @brief Read up to maxLen bytes into buf.
         * @return Number of bytes actually copied.
         */
        size_t read(char* buf, size_t maxLen) noexcept;

        /**
         * @brief Read bytes until \n, \r, or the buffer is full.
         *        The delimiter is consumed but not stored.
         * @return Number of bytes copied (excluding delimiter, always null-terminated).
         */
        size_t readLine(char* buf, size_t maxLen) noexcept;
    };

    // --------------------------------------------------------------------- stream operators

    /** is >> c  — read one character (no-op if empty) */
    inline InputStream& operator>>(InputStream& is, char& c)
    {
        if (!is.empty()) c = is.getChar();
        return is;
    }

    /**
     * @brief is >> word  — skip leading whitespace, then read a space-delimited word.
     *        Stops at whitespace or end of stream.  Result is always null-terminated.
     */
    inline InputStream& operator>>(InputStream& is, etl::istring& s)
    {
        s.clear();
        // Skip leading whitespace
        while (!is.empty())
        {
            char c = is.getChar();
            if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
            {
                if (!s.full()) s += c;
                break;
            }
        }
        // Read until whitespace or end
        while (!is.empty())
        {
            char c = is.getChar();
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') break;
            if (!s.full()) s += c;
        }
        return is;
    }

    /**
     * @brief Manipulator: skip leading whitespace characters.
     *        Usage:  is >> cli2::ws >> value;
     */
    inline InputStream& ws(InputStream& is)
    {
        while (!is.empty())
        {
            char c = is.peek();
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
                is.getChar();
            else
                break;
        }
        return is;
    }

    /** is >> cli2::ws */
    inline InputStream& operator>>(InputStream& is, InputStream& (*manip)(InputStream&))
        { return manip(is); }

} // namespace cli2