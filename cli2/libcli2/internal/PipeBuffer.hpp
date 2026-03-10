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
        static constexpr size_t CAPACITY = Configuration::PIPE_BUFFER_SIZE;

        PipeBuffer();

        void reset();
        size_t available() const { return size; }

        //OutputStream
        void putChar(char c) override;

        //InputStream
        inline bool empty() const override { return size == 0; }
        char getChar()  override;
        inline char peek() const override { return empty() ? '\0' : buffer[head]; }

    private:
        char buffer[CAPACITY];
        size_t head;
        size_t tail;
        size_t size;
    };

} // namespace cli2::internal
