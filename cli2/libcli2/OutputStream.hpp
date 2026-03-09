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

        // ------------------------------------------------------------------ helpers

        /** Write a null-terminated C-string. */
        void write(const char* s) noexcept
        {
            if (!s) return;
            while (*s) putChar(*s++);
        }

        /** Write a string_view. */
        void write(etl::string_view sv) noexcept
        {
            for (char c : sv) putChar(c);
        }

        /** Write \r\n. */
        void newline() noexcept { putChar('\r'); putChar('\n'); }

        /** Write a decimal representation of a signed integer. */
        void writeInt(int64_t v) noexcept
        {
            if (v < 0) { putChar('-'); writeUInt(static_cast<uint64_t>(-v)); }
            else       { writeUInt(static_cast<uint64_t>(v)); }
        }

        /** Write a decimal representation of an unsigned integer. */
        void writeUInt(uint64_t v) noexcept
        {
            if (v == 0) { putChar('0'); return; }
            char buf[20];
            uint8_t len = 0;
            while (v > 0) { buf[len++] = static_cast<char>('0' + v % 10); v /= 10; }
            for (int i = static_cast<int>(len) - 1; i >= 0; --i) putChar(buf[i]);
        }
    };
}