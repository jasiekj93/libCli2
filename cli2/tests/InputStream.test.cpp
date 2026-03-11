/**
 * @file InputStream.test.cpp
 * @brief Unit tests for cli2::InputStream helpers.
 */


#include <libcli2/InputStream.hpp>
#include "mock/StringInputStream.hpp"

#include <CppUTest/TestHarness.h>

using cli2::test::StringInputStream;

// ---------------------------------------------------------------------------

TEST_GROUP(InputStream)
{
    StringInputStream in;

    void setup()    override {}
    void teardown() override {}
};

TEST(InputStream, EmptyOnConstruction)
{
    StringInputStream empty;
    CHECK_TRUE(empty.empty());
}

TEST(InputStream, NotEmptyAfterReset)
{
    in.reset("abc");
    CHECK_FALSE(in.empty());
}

TEST(InputStream, GetCharReturnsCharsInOrder)
{
    in.reset("xyz");
    LONGS_EQUAL('x', in.getChar());
    LONGS_EQUAL('y', in.getChar());
    LONGS_EQUAL('z', in.getChar());
    CHECK_TRUE(in.empty());
}

TEST(InputStream, PeekDoesNotConsume)
{
    in.reset("AB");
    LONGS_EQUAL('A', in.peek());
    LONGS_EQUAL('A', in.peek());
    LONGS_EQUAL('A', in.getChar());
    LONGS_EQUAL('B', in.peek());
}

TEST(InputStream, ReadFillsBuffer)
{
    in.reset("hello");
    char buf[8]{};
    size_t n = in.read(etl::span<char>(buf, sizeof(buf)));
    LONGS_EQUAL(5, static_cast<long>(n));
    STRCMP_EQUAL("hello", buf);
    CHECK_TRUE(in.empty());
}

TEST(InputStream, ReadStopsAtBufferSize)
{
    in.reset("abcdef");
    char buf[3]{};
    size_t n = in.read(etl::span<char>(buf, 3));
    LONGS_EQUAL(3, static_cast<long>(n));
    LONGS_EQUAL('a', buf[0]);
    LONGS_EQUAL('b', buf[1]);
    LONGS_EQUAL('c', buf[2]);
    CHECK_FALSE(in.empty());
}

TEST(InputStream, ReadLineStopsAtNewline)
{
    in.reset("foo\nbar");
    char buf[16]{};
    size_t n = in.readLine(etl::span<char>(buf, sizeof(buf)));
    LONGS_EQUAL(3, static_cast<long>(n));
    STRCMP_EQUAL("foo", buf);
    // "bar" should still be available
    CHECK_FALSE(in.empty());
}

TEST(InputStream, ReadLineStopsAtCR)
{
    in.reset("line\rrest");
    char buf[16]{};
    in.readLine(etl::span<char>(buf, sizeof(buf)));
    STRCMP_EQUAL("line", buf);
}

TEST(InputStream, ReadLineNullTerminates)
{
    in.reset("abc");
    char buf[8]{};
    size_t n = in.readLine(etl::span<char>(buf, sizeof(buf)));
    LONGS_EQUAL(3, static_cast<long>(n));
    LONGS_EQUAL('\0', buf[3]);
}

TEST(InputStream, OperatorRightShift_Char)
{
    in.reset("Q");
    char c = '\0';
    in >> c;
    LONGS_EQUAL('Q', c);
}

TEST(InputStream, OperatorRightShift_CharNoOpOnEmpty)
{
    StringInputStream empty;
    char c = 'X';
    empty >> c;
    LONGS_EQUAL('X', c);   // unchanged
}

TEST(InputStream, OperatorRightShift_String_SkipsLeadingWhitespace)
{
    in.reset("  hello world");
    etl::string<32> word;
    in >> word;
    STRCMP_EQUAL("hello", word.c_str());
}

TEST(InputStream, OperatorRightShift_String_TwoWords)
{
    in.reset("alpha beta");
    etl::string<32> w1, w2;
    in >> w1 >> w2;
    STRCMP_EQUAL("alpha", w1.c_str());
    STRCMP_EQUAL("beta", w2.c_str());
}
