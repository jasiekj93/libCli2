/**
 * @file PipeBuffer.test.cpp
 * @brief Unit tests for cli2::internal::PipeBuffer.
 */

#include <libcli2/internal/PipeBuffer.hpp>

#include <CppUTest/TestHarness.h>

using cli2::internal::PipeBuffer;

// ---------------------------------------------------------------------------

TEST_GROUP(PipeBuffer)
{
    PipeBuffer buf;

    void setup()    override { buf.reset(); }
    void teardown() override {}
};

TEST(PipeBuffer, EmptyAfterConstruction)
{
    CHECK_TRUE(buf.empty());
    LONGS_EQUAL(0, static_cast<long>(buf.available()));
}

TEST(PipeBuffer, PutCharMakesNonEmpty)
{
    buf.putChar('A');
    CHECK_FALSE(buf.empty());
    LONGS_EQUAL(1, static_cast<long>(buf.available()));
}

TEST(PipeBuffer, GetCharReturnsPutChar)
{
    buf.putChar('Z');
    LONGS_EQUAL('Z', buf.getChar());
    CHECK_TRUE(buf.empty());
}

TEST(PipeBuffer, FIFOOrder)
{
    buf.putChar('1');
    buf.putChar('2');
    buf.putChar('3');
    LONGS_EQUAL('1', buf.getChar());
    LONGS_EQUAL('2', buf.getChar());
    LONGS_EQUAL('3', buf.getChar());
    CHECK_TRUE(buf.empty());
}

TEST(PipeBuffer, PeekDoesNotConsume)
{
    buf.putChar('X');
    LONGS_EQUAL('X', buf.peek());
    LONGS_EQUAL('X', buf.peek());
    CHECK_FALSE(buf.empty());
    LONGS_EQUAL('X', buf.getChar());
    CHECK_TRUE(buf.empty());
}

TEST(PipeBuffer, AvailableTracksSize)
{
    buf.putChar('a');
    buf.putChar('b');
    LONGS_EQUAL(2, static_cast<long>(buf.available()));
    buf.getChar();
    LONGS_EQUAL(1, static_cast<long>(buf.available()));
}

TEST(PipeBuffer, ResetClearsData)
{
    buf.putChar('a');
    buf.putChar('b');
    buf.reset();
    CHECK_TRUE(buf.empty());
    LONGS_EQUAL(0, static_cast<long>(buf.available()));
}

TEST(PipeBuffer, WriteStringView)
{
    // PipeBuffer::putChar is called repeatedly via OutputStream::write
    buf.write("hello");
    LONGS_EQUAL(5, static_cast<long>(buf.available()));
    char result[8]{};
    for (size_t i = 0; i < 5; ++i)
        result[i] = buf.getChar();
    STRCMP_EQUAL("hello", result);
}

TEST(PipeBuffer, WrapAroundRingBuffer)
{
    // Fill nearly full then drain, repeat to exercise wrap-around
    static constexpr size_t HALF = PipeBuffer::CAPACITY / 2;
    for (size_t i = 0; i < HALF; ++i)
        buf.putChar('A');
    for (size_t i = 0; i < HALF; ++i)
        buf.getChar();

    for (size_t i = 0; i < HALF; ++i)
        buf.putChar('B');

    LONGS_EQUAL(static_cast<long>(HALF), static_cast<long>(buf.available()));

    for (size_t i = 0; i < HALF; ++i)
        LONGS_EQUAL('B', buf.getChar());

    CHECK_TRUE(buf.empty());
}

TEST(PipeBuffer, PeekOnEmptyReturnsNull)
{
    CHECK_TRUE(buf.empty());
    LONGS_EQUAL('\0', buf.peek());
}
