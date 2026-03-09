#pragma once

/**
 * @file InputStream.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <cstddef>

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

        // ------------------------------------------------------------------ helpers

        /**
         * @brief Read up to maxLen bytes into buf.
         * @return Number of bytes actually copied.
         */
        size_t read(char* buf, size_t maxLen) noexcept
        {
            size_t n = 0;
            while (n < maxLen && !empty())
                buf[n++] = getChar();
            return n;
        }

        /**
         * @brief Read bytes until \n, \r, or the buffer is full.
         *        The delimiter is consumed but not stored.
         * @return Number of bytes copied (excluding delimiter, always null-terminated).
         */
        size_t readLine(char* buf, size_t maxLen) noexcept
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
    };
}