/**
 * @file PipeBuffer.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/internal/PipeBuffer.hpp>

namespace cli2::internal
{
    PipeBuffer::PipeBuffer()  : head_(0), tail_(0), size_(0) {}

    void PipeBuffer::reset() 
    {
        head_ = tail_ = size_ = 0;
    }

    void PipeBuffer::putChar(char c) 
    {
        if (size_ < CAPACITY)
        {
            buf_[tail_] = c;
            tail_ = (tail_ + 1) % CAPACITY;
            ++size_;
        }
        // If full: silently drop (no heap, no exceptions)
    }

    char PipeBuffer::getChar() 
    {
        if (size_ == 0) return '\0';
        char c = buf_[head_];
        head_ = (head_ + 1) % CAPACITY;
        --size_;
        return c;
    }

} // namespace cli2::internal
