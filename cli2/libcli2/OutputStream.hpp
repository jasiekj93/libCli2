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
        virtual void flush() noexcept {}

        // ------------------------------------------------------------------ helpers

        /** Write a string_view (also accepts const char* via implicit conversion). */
        void write(etl::string_view sv) noexcept;

        /** Write \r\n. */
        void newline() noexcept;

        /** Write a decimal representation of a signed integer. */
        void writeInt(int64_t v) noexcept;

        /** Write a decimal representation of an unsigned integer. */
        void writeUInt(uint64_t v) noexcept;
    };

    // --------------------------------------------------------------------- stream operators

    /** os << 'x' */
    inline OutputStream& operator<<(OutputStream& os, char c)
        { os.putChar(c); return os; }

    /** os << "text" or os << string_view */
    inline OutputStream& operator<<(OutputStream& os, etl::string_view sv)
        { os.write(sv); return os; }

    /** os << 42LL */
    inline OutputStream& operator<<(OutputStream& os, int64_t v)
        { os.writeInt(v); return os; }

    /** os << 42ULL */
    inline OutputStream& operator<<(OutputStream& os, uint64_t v)
        { os.writeUInt(v); return os; }

    /** os << 42 */
    inline OutputStream& operator<<(OutputStream& os, int v)
        { os.writeInt(static_cast<int64_t>(v)); return os; }

    /** os << 42u */
    inline OutputStream& operator<<(OutputStream& os, unsigned v)
        { os.writeUInt(static_cast<uint64_t>(v)); return os; }

    /** os << true → "true" / "false" */
    inline OutputStream& operator<<(OutputStream& os, bool v)
        { os.write(v ? "true" : "false"); return os; }

    /** Manipulator support:  os << cli2::endl */
    inline OutputStream& endl(OutputStream& os)  { os.newline(); return os; }

    /** Flush the underlying sink:  os << cli2::flush */
    inline OutputStream& flush(OutputStream& os)  { os.flush();   return os; }

    /** os << cli2::endl  /  os << cli2::flush */
    inline OutputStream& operator<<(OutputStream& os, OutputStream& (*manip)(OutputStream&))
        { return manip(os); }

} // namespace cli2