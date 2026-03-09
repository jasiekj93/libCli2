/**
 * @file OutputStream.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/OutputStream.hpp>

namespace cli2
{
    void OutputStream::write(etl::string_view sv) noexcept
    {
        for (char c : sv) putChar(c);
    }

    void OutputStream::newline() noexcept
    {
        putChar('\r');
        putChar('\n');
    }

    void OutputStream::writeInt(int64_t v) noexcept
    {
        if (v < 0) { putChar('-'); writeUInt(static_cast<uint64_t>(-v)); }
        else       { writeUInt(static_cast<uint64_t>(v)); }
    }

    void OutputStream::writeUInt(uint64_t v) noexcept
    {
        if (v == 0) { putChar('0'); return; }
        char buf[20];
        uint8_t len = 0;
        while (v > 0) { buf[len++] = static_cast<char>('0' + v % 10); v /= 10; }
        for (int i = static_cast<int>(len) - 1; i >= 0; --i) putChar(buf[i]);
    }

} // namespace cli2
