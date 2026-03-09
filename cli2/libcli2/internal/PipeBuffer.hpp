#pragma once

/**
 * @file PipeBuffer.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 *
 * Fixed-size ring buffer implementing both OutputStream (write side) and
 * InputStream (read side).  Used to connect the stdout of one pipeline stage
 * to the stdin of the next stage.
 */

#include <libcli2/Configuration.hpp>
#include <libcli2/OutputStream.hpp>
#include <libcli2/InputStream.hpp>

namespace cli2::internal
{
    class PipeBuffer : public OutputStream, public InputStream
    {
    public:
        // Capacity is fixed at compile time via Configuration
        static constexpr size_t CAPACITY = Configuration::PIPE_BUFFER_SIZE;

        PipeBuffer() noexcept : head_(0), tail_(0), size_(0) {}

        void reset() noexcept { head_ = tail_ = size_ = 0; }

        // ------------------------------------------------------- OutputStream

        void putChar(char c) noexcept override
        {
            if (size_ < CAPACITY)
            {
                buf_[tail_] = c;
                tail_ = (tail_ + 1) % CAPACITY;
                ++size_;
            }
            // If full: silently drop (no heap, no exceptions)
        }

        // ------------------------------------------------------- InputStream

        bool empty() const noexcept override { return size_ == 0; }

        char getChar() noexcept override
        {
            if (size_ == 0) return '\0';
            char c = buf_[head_];
            head_ = (head_ + 1) % CAPACITY;
            --size_;
            return c;
        }

        size_t available() const noexcept { return size_; }

    private:
        char   buf_[CAPACITY];
        size_t head_;
        size_t tail_;
        size_t size_;
    };

} // namespace cli2::internal
