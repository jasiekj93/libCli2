#pragma once

/**
 * @file OutputStream.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <cstdint>

#include <etl/string_view.h>

namespace cli2
{
    /**
     * @brief Abstract byte sink.
     *
     * The only pure-virtual method is putChar().  All other helpers are
     * implemented in terms of it, so concrete classes only have to override
     * one method.
     */
    class OutputStream
    {
    public:
        virtual ~OutputStream() = default;

        /// Write a single byte.  The one method every concrete class must implement.
        virtual void putChar(char c) = 0;

        /**
         * @brief Flush any internal write buffer to the underlying sink.
         *        The default implementation is a no-op; override when buffering is used.
         */
        virtual void flush()  {}

        void write(etl::string_view);
        void newline();
        void writeInt(int64_t);
        void writeUInt(uint64_t);
    };

    /** os << 'x' */
    OutputStream& operator<<(OutputStream&, char c);

    /** os << "text" or os << string_view */
    OutputStream& operator<<(OutputStream&, etl::string_view);

    /** os << "text" */
    OutputStream& operator<<(OutputStream&, const char*);

    /** os << 42LL */
    OutputStream& operator<<(OutputStream&, int64_t);

    /** os << 42ULL */
    OutputStream& operator<<(OutputStream&, uint64_t);

    /** os << 42 */
    OutputStream& operator<<(OutputStream&, int);

    /** os << 42u */
    OutputStream& operator<<(OutputStream&, unsigned);

    /** os << true → "true" / "false" */
    OutputStream& operator<<(OutputStream&, bool);

    /** Manipulator support:  os << cli2::endl */
    OutputStream& endl(OutputStream& os);  

    /** Flush the underlying sink:  os << cli2::flush */
    OutputStream& flush(OutputStream& os);  

    /** os << cli2::endl  /  os << cli2::flush */
    OutputStream& operator<<(OutputStream& os, OutputStream& (*manip)(OutputStream&));

} // namespace cli2