#include "PipeBuffer.hpp"

using namespace cli2::internal;

PipeBuffer::PipeBuffer()  
    : head(0)
    , tail(0)
    , size(0) 
{
}

void PipeBuffer::reset() 
{
    head = tail = size = 0;
}

void PipeBuffer::putChar(char c) 
{
    if (size < CAPACITY)
    {
        buffer[tail] = c;
        tail = (tail + 1) % CAPACITY;
        ++size;
    }
    // If full: silently drop (no heap, no exceptions)
}

char PipeBuffer::getChar() 
{
    if (size == 0) 
        return '\0';

    char c = buffer[head];
    head = (head + 1) % CAPACITY;
    --size;
    return c;
}
