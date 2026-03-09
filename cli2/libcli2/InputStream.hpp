#pragma once

/**
 * @file InputStream.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <cstddef>

#include <etl/string.h>
#include <etl/span.h>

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
        size_t read(etl::span<char> buffer);

        /**
         * @brief Read bytes until \n, \r, or the buffer is full.
         *        The delimiter is consumed but not stored.
         * @return Number of bytes copied (excluding delimiter, always null-terminated).
         */
        size_t readLine(etl::span<char> buffer);
    };


    /** is >> c  — read one character (no-op if empty) */
    InputStream& operator>>(InputStream&, char&);

    /**
     * @brief is >> word  — skip leading whitespace, then read a space-delimited word.
     *        Stops at whitespace or end of stream.  Result is always null-terminated.
     */
    InputStream& operator>>(InputStream&, etl::istring&);
    

    /**
     * @brief Manipulator: skip leading whitespace characters.
     *        Usage:  is >> cli2::ws >> value;
     */
    InputStream& ws(InputStream&);
    

    /** is >> cli2::ws */
    InputStream& operator>>(InputStream&, InputStream& (*manip)(InputStream&));
        

} // namespace cli2