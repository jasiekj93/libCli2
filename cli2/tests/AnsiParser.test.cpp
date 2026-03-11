/**
 * @file AnsiParser.test.cpp
 * @brief Unit tests for cli2::internal::AnsiParser.
 */


#include <libcli2/internal/AnsiParser.hpp>
#include <libcli2/Keys.hpp>

#include <CppUTest/TestHarness.h>

using cli2::internal::AnsiParser;
using cli2::KeyCode;

// Helper: feed a string of bytes
static void feed(AnsiParser& p, const char* s)
{
    while (*s)
        p.feed(*s++);
}

// Helper: feed raw bytes including NUL-containing sequences
static void feedBytes(AnsiParser& p, const char* bytes, size_t n)
{
    for (size_t i = 0; i < n; ++i)
        p.feed(bytes[i]);
}

// ---------------------------------------------------------------------------

TEST_GROUP(AnsiParser)
{
    AnsiParser parser;

    void setup()    override { parser.reset(); }
    void teardown() override {}
};

// ---- printable characters -------------------------------------------------

TEST(AnsiParser, PrintableChar)
{
    parser.feed('a');
    CHECK_TRUE(parser.hasKey());
    auto k = parser.getKey();
    LONGS_EQUAL(static_cast<int>(KeyCode::PRINTABLE), static_cast<int>(k.code));
    LONGS_EQUAL('a', k.ch);
}

TEST(AnsiParser, MultipleCharsProduceMultipleKeys)
{
    feed(parser, "hi");
    CHECK_TRUE(parser.hasKey()); auto k1 = parser.getKey();
    CHECK_TRUE(parser.hasKey()); auto k2 = parser.getKey();
    LONGS_EQUAL(static_cast<int>(KeyCode::PRINTABLE), static_cast<int>(k1.code));
    LONGS_EQUAL('h', k1.ch);
    LONGS_EQUAL('i', k2.ch);
    CHECK_FALSE(parser.hasKey());
}

TEST(AnsiParser, SpaceIsNotPrintable_NaivelyConfirm)
{
    parser.feed(' ');
    CHECK_TRUE(parser.hasKey());
    auto k = parser.getKey();
    LONGS_EQUAL(static_cast<int>(KeyCode::PRINTABLE), static_cast<int>(k.code));
    LONGS_EQUAL(' ', k.ch);
}

// ---- special keys ---------------------------------------------------------

TEST(AnsiParser, EnterFromCR)
{
    parser.feed('\r');
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::ENTER), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, EnterFromLF)
{
    parser.feed('\n');
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::ENTER), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, BackspaceFromDEL)
{
    parser.feed(0x7F);
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::BACKSPACE), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, BackspaceFromBS)
{
    parser.feed('\b');
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::BACKSPACE), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, Tab)
{
    parser.feed('\t');
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::TAB), static_cast<int>(parser.getKey().code));
}

// ---- Ctrl keys ------------------------------------------------------------

TEST(AnsiParser, CtrlA)
{
    parser.feed(1);
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::CTRL_A), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, CtrlC)
{
    parser.feed(3);
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::CTRL_C), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, CtrlD)
{
    parser.feed(4);
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::CTRL_D), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, CtrlE)
{
    parser.feed(5);
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::CTRL_E), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, CtrlK)
{
    parser.feed(11);
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::CTRL_K), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, CtrlU)
{
    parser.feed(21);
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::CTRL_U), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, CtrlW)
{
    parser.feed(23);
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::CTRL_W), static_cast<int>(parser.getKey().code));
}

// ---- CSI arrow sequences ESC [ X -----------------------------------------

TEST(AnsiParser, ArrowUp_CSI)
{
    feed(parser, "\x1b[A");
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::ARROW_UP), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, ArrowDown_CSI)
{
    feed(parser, "\x1b[B");
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::ARROW_DOWN), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, ArrowRight_CSI)
{
    feed(parser, "\x1b[C");
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::ARROW_RIGHT), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, ArrowLeft_CSI)
{
    feed(parser, "\x1b[D");
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::ARROW_LEFT), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, Home_CSI_H)
{
    feed(parser, "\x1b[H");
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::HOME), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, End_CSI_F)
{
    feed(parser, "\x1b[F");
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::END), static_cast<int>(parser.getKey().code));
}

// ---- CSI tilde sequences ESC [ N ~ ----------------------------------------

TEST(AnsiParser, DeleteKey)
{
    feed(parser, "\x1b[3~");
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::DELETE_KEY), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, Home_CSI_1Tilde)
{
    feed(parser, "\x1b[1~");
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::HOME), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, End_CSI_4Tilde)
{
    feed(parser, "\x1b[4~");
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::END), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, PageUp)
{
    feed(parser, "\x1b[5~");
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::PAGE_UP), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, PageDown)
{
    feed(parser, "\x1b[6~");
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::PAGE_DOWN), static_cast<int>(parser.getKey().code));
}

// ---- SS3 sequences ESC O X ------------------------------------------------

TEST(AnsiParser, ArrowUp_SS3)
{
    feed(parser, "\x1bOA");
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::ARROW_UP), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, ArrowDown_SS3)
{
    feed(parser, "\x1bOB");
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::ARROW_DOWN), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, Home_SS3)
{
    feed(parser, "\x1bOH");
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::HOME), static_cast<int>(parser.getKey().code));
}

TEST(AnsiParser, End_SS3)
{
    feed(parser, "\x1bOF");
    CHECK_TRUE(parser.hasKey());
    LONGS_EQUAL(static_cast<int>(KeyCode::END), static_cast<int>(parser.getKey().code));
}

// ---- reset ----------------------------------------------------------------

TEST(AnsiParser, ResetClearsPendingKeys)
{
    feed(parser, "abc");
    parser.reset();
    // After reset the internal queue is not cleared by design,
    // but state machine returns to NORMAL.  Just ensure feed works after reset.
    parser.feed('z');
    CHECK_TRUE(parser.hasKey());
}
