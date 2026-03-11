/**
 * @file LineEditor.test.cpp
 * @brief Unit tests for cli2::internal::LineEditor.
 */


#include <libcli2/internal/LineEditor.hpp>
#include <libcli2/internal/History.hpp>
#include <libcli2/Keys.hpp>
#include "mock/StringOutputStream.hpp"

#include <CppUTest/TestHarness.h>

using cli2::internal::LineEditor;
using cli2::internal::History;
using cli2::KeyCode;
using cli2::Key;
using cli2::test::StringOutputStream;

// Helper: construct a printable key
static Key printKey(char c)
{
    return {KeyCode::PRINTABLE, c};
}

static Key specialKey(KeyCode code)
{
    return {code, '\0'};
}

// ---------------------------------------------------------------------------

TEST_GROUP(LineEditor)
{
    StringOutputStream<256> out;
    History hist;
    LineEditor editor;

    void setup() override
    {
        editor.reset();
        editor.setOutput(out);
        editor.setHistory(hist);
        out.clear();
    }

    void teardown() override {}

    // Type a string of characters
    void typeString(const char* s)
    {
        while (*s)
        {
            editor.handleKey(printKey(*s));
            ++s;
        }
    }

    // Submit line with Enter
    void pressEnter()
    {
        editor.handleKey(specialKey(KeyCode::ENTER));
    }
};

// ---- basic line entry -----------------------------------------------------

TEST(LineEditor, InitiallyNotComplete)
{
    CHECK_FALSE(editor.isComplete());
}

TEST(LineEditor, EnterMakesComplete)
{
    typeString("hello");
    editor.handleKey({KeyCode::ENTER, '\0'});
    CHECK_TRUE(editor.isComplete());
}

TEST(LineEditor, TypedCharsAreInLine)
{
    typeString("world");
    editor.handleKey({KeyCode::ENTER, '\0'});
    STRCMP_EQUAL("world", editor.getLine());
}

TEST(LineEditor, EmptyLineAfterJustEnter)
{
    editor.handleKey({KeyCode::ENTER, '\0'});
    CHECK_TRUE(editor.isComplete());
    STRCMP_EQUAL("", editor.getLine());
}

// ---- reset --------------------------------------------------------------

TEST(LineEditor, ResetClearsLine)
{
    typeString("abc");
    editor.reset();
    CHECK_FALSE(editor.isComplete());
    STRCMP_EQUAL("", editor.getLine());
}

// ---- Ctrl+C abort ---------------------------------------------------------

TEST(LineEditor, CtrlCAborts)
{
    typeString("partial");
    editor.handleKey(specialKey(KeyCode::CTRL_C));
    CHECK_TRUE(editor.isComplete());
    CHECK_TRUE(editor.wasAborted());
}

// ---- Backspace ------------------------------------------------------------

TEST(LineEditor, BackspaceDeletesPrevChar)
{
    typeString("abc");
    editor.handleKey(specialKey(KeyCode::BACKSPACE));
    editor.handleKey({KeyCode::ENTER, '\0'});
    STRCMP_EQUAL("ab", editor.getLine());
}

TEST(LineEditor, BackspaceAtStartIsNoop)
{
    editor.handleKey(specialKey(KeyCode::BACKSPACE));
    editor.handleKey({KeyCode::ENTER, '\0'});
    STRCMP_EQUAL("", editor.getLine());
}

// ---- Delete ---------------------------------------------------------------

TEST(LineEditor, DeleteRemovesCharAtCursor)
{
    typeString("abc");
    // Move cursor back 2 positions to be at 'b'
    editor.handleKey(specialKey(KeyCode::ARROW_LEFT));
    editor.handleKey(specialKey(KeyCode::ARROW_LEFT));
    editor.handleKey(specialKey(KeyCode::DELETE_KEY));
    editor.handleKey({KeyCode::ENTER, '\0'});
    STRCMP_EQUAL("ac", editor.getLine());
}

// ---- Cursor movement ------------------------------------------------------

TEST(LineEditor, ArrowLeftThenInsert)
{
    typeString("ac");
    // move left 1
    editor.handleKey(specialKey(KeyCode::ARROW_LEFT));
    // insert 'b' between 'a' and 'c'
    editor.handleKey(printKey('b'));
    editor.handleKey({KeyCode::ENTER, '\0'});
    STRCMP_EQUAL("abc", editor.getLine());
}

TEST(LineEditor, HomeMovesToStart)
{
    typeString("end");
    editor.handleKey(specialKey(KeyCode::HOME));
    editor.handleKey(printKey('X'));
    editor.handleKey({KeyCode::ENTER, '\0'});
    STRCMP_EQUAL("Xend", editor.getLine());
}

TEST(LineEditor, EndMovesToEnd)
{
    typeString("abc");
    // go home then end then type
    editor.handleKey(specialKey(KeyCode::HOME));
    editor.handleKey(specialKey(KeyCode::END));
    editor.handleKey(printKey('Z'));
    editor.handleKey({KeyCode::ENTER, '\0'});
    STRCMP_EQUAL("abcZ", editor.getLine());
}

TEST(LineEditor, CtrlAIsSameAsHome)
{
    typeString("end");
    editor.handleKey(specialKey(KeyCode::CTRL_A));
    editor.handleKey(printKey('X'));
    editor.handleKey({KeyCode::ENTER, '\0'});
    STRCMP_EQUAL("Xend", editor.getLine());
}

TEST(LineEditor, CtrlEIsSameAsEnd)
{
    typeString("abc");
    editor.handleKey(specialKey(KeyCode::HOME));
    editor.handleKey(specialKey(KeyCode::CTRL_E));
    editor.handleKey(printKey('!'));
    editor.handleKey({KeyCode::ENTER, '\0'});
    STRCMP_EQUAL("abc!", editor.getLine());
}

// ---- Kill commands --------------------------------------------------------

TEST(LineEditor, CtrlKKillsToEnd)
{
    typeString("hello world");
    // Move cursor 5 positions from end to after 'hello '
    for (int i = 0; i < 5; ++i)
        editor.handleKey(specialKey(KeyCode::ARROW_LEFT));
    editor.handleKey(specialKey(KeyCode::CTRL_K));
    editor.handleKey({KeyCode::ENTER, '\0'});
    STRCMP_EQUAL("hello ", editor.getLine());
}

TEST(LineEditor, CtrlUKillsWholeLine)
{
    typeString("something");
    editor.handleKey(specialKey(KeyCode::CTRL_U));
    editor.handleKey({KeyCode::ENTER, '\0'});
    STRCMP_EQUAL("", editor.getLine());
}

TEST(LineEditor, CtrlWKillsLastWord)
{
    typeString("foo bar");
    editor.handleKey(specialKey(KeyCode::CTRL_W));
    editor.handleKey({KeyCode::ENTER, '\0'});
    STRCMP_EQUAL("foo ", editor.getLine());
}

// ---- History via arrow keys -----------------------------------------------

TEST(LineEditor, ArrowUpLoadsOlderHistory)
{
    hist.push("cmd1");
    hist.push("cmd2");
    editor.handleKey(specialKey(KeyCode::ARROW_UP));
    editor.handleKey({KeyCode::ENTER, '\0'});
    STRCMP_EQUAL("cmd2", editor.getLine());
}

TEST(LineEditor, ArrowDownReturnsToNewer)
{
    hist.push("cmd1");
    hist.push("cmd2");
    editor.handleKey(specialKey(KeyCode::ARROW_UP)); // cmd2
    editor.handleKey(specialKey(KeyCode::ARROW_UP)); // cmd1
    editor.handleKey(specialKey(KeyCode::ARROW_DOWN)); // cmd2
    editor.handleKey({KeyCode::ENTER, '\0'});
    STRCMP_EQUAL("cmd2", editor.getLine());
}

// ---- Push to history on Enter ----------------------------------------------

TEST(LineEditor, LineIsPushedToHistoryOnEnter)
{
    LONGS_EQUAL(0, static_cast<long>(hist.size()));
    typeString("run");
    editor.handleKey({KeyCode::ENTER, '\0'});
    LONGS_EQUAL(1, static_cast<long>(hist.size()));
}
