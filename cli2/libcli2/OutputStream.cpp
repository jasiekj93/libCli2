#include "OutputStream.hpp"

using namespace cli2;

void OutputStream::write(etl::string_view string) 
{
    for (char c : string) 
        putChar(c);
}

void OutputStream::newline() 
{
    putChar('\r');
    putChar('\n');
    flush();
}

void OutputStream::writeInt(int64_t v) 
{
    if (v < 0) 
    { 
        putChar('-'); 
        writeUInt(static_cast<uint64_t>(-v)); 
    } 
    else       
        writeUInt(static_cast<uint64_t>(v)); 
}

void OutputStream::writeUInt(uint64_t v) 
{
    if (v == 0) 
    { 
        putChar('0'); 
        return; 
    }

    char buffer[20];
    uint8_t length = 0;

    while (v > 0) 
    { 
        buffer[length++] = '0' + (v % 10);
        v /= 10;
    }

    for (int i = static_cast<int>(length) - 1; i >= 0; --i) 
        putChar(buffer[i]);
}


namespace cli2
{
    OutputStream& operator<<(OutputStream& stream, char c)
    { 
        stream.putChar(c); 
        return stream; 
    }

    OutputStream& operator<<(OutputStream& stream, etl::string_view sv)
    { 
        stream.write(sv); 
        return stream;
    }

    OutputStream &operator<<(OutputStream &stream, const char* str)
    {
        stream.write(etl::string_view(str));
        return stream;
    }

    OutputStream& operator<<(OutputStream& stream, int64_t v)
    { 
        stream.writeInt(v); 
        return stream; 
    }

    OutputStream& operator<<(OutputStream& stream, uint64_t v)
    { 
        stream.writeUInt(v); 
        return stream; 
    }

    OutputStream& operator<<(OutputStream& stream, int v)
    { 
        stream.writeInt(static_cast<int64_t>(v)); 
        return stream; 
    }

    OutputStream& operator<<(OutputStream& stream, unsigned v)
    { 
        stream.writeUInt(static_cast<uint64_t>(v)); 
        return stream; 
    }

    OutputStream& operator<<(OutputStream& stream, bool v)
    { 
        stream.write(v ? "true" : "false"); 
        return stream; 
    }

    OutputStream& endl(OutputStream& stream)  
    { 
        stream.newline(); 
        return stream; 
    }

    OutputStream& flush(OutputStream& stream)  
    { 
        stream.flush();   
        return stream; 
    }

    OutputStream& operator<<(OutputStream& stream, OutputStream& (*manip)(OutputStream&))
    { 
        return manip(stream); 
    }

} // namespace cli2
