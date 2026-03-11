/**
 * @file OutputStream.test.cpp
 * @brief Unit tests for cli2::OutputStream helpers.
 */


#include <libcli2/OutputStream.hpp>
#include "mock/StringOutputStream.hpp"

#include <CppUTest/TestHarness.h>

using cli2::test::StringOutputStream;

// ---------------------------------------------------------------------------

TEST_GROUP(OutputStream)
{
    StringOutputStream<256> out;

    void setup()    override { out.clear(); }
    void teardown() override {}
};

TEST(OutputStream, PutCharWritesSingleByte)
{
    out.putChar('X');
    STRCMP_EQUAL("X", out.str());
}

TEST(OutputStream, WriteStringView)
{
    out.write("hello");
    STRCMP_EQUAL("hello", out.str());
}

TEST(OutputStream, WriteEmptyStringView)
{
    out.write("");
    LONGS_EQUAL(0, static_cast<long>(out.size()));
}

TEST(OutputStream, Newline)
{
    out.newline();
    STRCMP_EQUAL("\r\n", out.str());
}

TEST(OutputStream, WriteUInt_Zero)
{
    out.writeUInt(0);
    STRCMP_EQUAL("0", out.str());
}

TEST(OutputStream, WriteUInt_SingleDigit)
{
    out.writeUInt(7);
    STRCMP_EQUAL("7", out.str());
}

TEST(OutputStream, WriteUInt_MultiDigit)
{
    out.writeUInt(12345);
    STRCMP_EQUAL("12345", out.str());
}

TEST(OutputStream, WriteUInt_LargeValue)
{
    out.writeUInt(4294967295ULL);
    STRCMP_EQUAL("4294967295", out.str());
}

TEST(OutputStream, WriteInt_Positive)
{
    out.writeInt(42);
    STRCMP_EQUAL("42", out.str());
}

TEST(OutputStream, WriteInt_Negative)
{
    out.writeInt(-99);
    STRCMP_EQUAL("-99", out.str());
}

TEST(OutputStream, WriteInt_Zero)
{
    out.writeInt(0);
    STRCMP_EQUAL("0", out.str());
}

TEST(OutputStream, OperatorShift_Char)
{
    out << 'Z';
    STRCMP_EQUAL("Z", out.str());
}

TEST(OutputStream, OperatorShift_StringView)
{
    out << etl::string_view("world");
    STRCMP_EQUAL("world", out.str());
}

TEST(OutputStream, OperatorShift_Int64_Positive)
{
    out << static_cast<int64_t>(100);
    STRCMP_EQUAL("100", out.str());
}

TEST(OutputStream, OperatorShift_Int64_Negative)
{
    out << static_cast<int64_t>(-1);
    STRCMP_EQUAL("-1", out.str());
}

TEST(OutputStream, OperatorShift_Uint64)
{
    out << static_cast<uint64_t>(999);
    STRCMP_EQUAL("999", out.str());
}

TEST(OutputStream, OperatorShift_Int)
{
    out << static_cast<int>(77);
    STRCMP_EQUAL("77", out.str());
}

TEST(OutputStream, OperatorShift_Unsigned)
{
    out << static_cast<unsigned>(255u);
    STRCMP_EQUAL("255", out.str());
}

TEST(OutputStream, OperatorShift_ChainedWrites)
{
    out << etl::string_view("foo") << ':' << static_cast<int>(3);
    STRCMP_EQUAL("foo:3", out.str());
}

TEST(OutputStream, EndlManipulator)
{
    out << cli2::endl;
    STRCMP_EQUAL("\r\n", out.str());
}
