#include "OutputStream.hpp"

using namespace cli2;

void OutputStream::write(etl::string_view sv) 
{
    for (char c : sv) putChar(c);
}

void OutputStream::newline() 
{
    putChar('\r');
    putChar('\n');
}

void OutputStream::writeInt(int64_t v) 
{
    if (v < 0) { putChar('-'); writeUInt(static_cast<uint64_t>(-v)); }
    else       { writeUInt(static_cast<uint64_t>(v)); }
}

void OutputStream::writeUInt(uint64_t v) 
{
    if (v == 0) { putChar('0'); return; }
    char buf[20];
    uint8_t len = 0;
    while (v > 0) { buf[len++] = static_cast<char>('0' + v % 10); v /= 10; }
    for (int i = static_cast<int>(len) - 1; i >= 0; --i) putChar(buf[i]);
}


namespace cli2
{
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
