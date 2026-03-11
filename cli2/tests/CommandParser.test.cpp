/**
 * @file CommandParser.test.cpp
 * @brief Unit tests for cli2::internal::CommandParser.
 */

#include <libcli2/internal/CommandParser.hpp>

#include <CppUTest/TestHarness.h>

using cli2::internal::CommandParser;
using cli2::internal::Pipeline;
using cli2::internal::Redirect;

// ---------------------------------------------------------------------------

TEST_GROUP(CommandParser) {};

// ---- single command -------------------------------------------------------

TEST(CommandParser, EmptyLineGivesEmptyPipeline)
{
    auto pl = CommandParser::parse("");
    CHECK_TRUE(pl.empty());
}

TEST(CommandParser, WhitespaceOnlyGivesEmptyPipeline)
{
    auto pl = CommandParser::parse("   ");
    CHECK_TRUE(pl.empty());
}

TEST(CommandParser, SingleCommandNoArgs)
{
    auto pl = CommandParser::parse("ls");
    LONGS_EQUAL(1, static_cast<long>(pl.stages.size()));
    STRCMP_EQUAL("ls", pl.stages[0].name());
    LONGS_EQUAL(1, static_cast<long>(pl.stages[0].args.size()));
}

TEST(CommandParser, SingleCommandOneArg)
{
    auto pl = CommandParser::parse("cat file.txt");
    LONGS_EQUAL(1, static_cast<long>(pl.stages.size()));
    STRCMP_EQUAL("cat",      pl.stages[0].args[0].c_str());
    STRCMP_EQUAL("file.txt", pl.stages[0].args[1].c_str());
}

TEST(CommandParser, SingleCommandMultipleArgs)
{
    auto pl = CommandParser::parse("ls -l -a /tmp");
    LONGS_EQUAL(1, static_cast<long>(pl.stages.size()));
    LONGS_EQUAL(4, static_cast<long>(pl.stages[0].args.size()));
    STRCMP_EQUAL("-l",  pl.stages[0].args[1].c_str());
    STRCMP_EQUAL("-a",  pl.stages[0].args[2].c_str());
    STRCMP_EQUAL("/tmp", pl.stages[0].args[3].c_str());
}

// ---- pipes ----------------------------------------------------------------

TEST(CommandParser, TwoPipeStages)
{
    auto pl = CommandParser::parse("cat file | grep foo");
    LONGS_EQUAL(2, static_cast<long>(pl.stages.size()));
    STRCMP_EQUAL("cat",  pl.stages[0].name());
    STRCMP_EQUAL("grep", pl.stages[1].name());
    STRCMP_EQUAL("foo",  pl.stages[1].args[1].c_str());
}

TEST(CommandParser, ThreePipeStages)
{
    auto pl = CommandParser::parse("cat f | grep x | wc");
    LONGS_EQUAL(3, static_cast<long>(pl.stages.size()));
}

// ---- redirect > and >> ----------------------------------------------------

TEST(CommandParser, RedirectTruncate)
{
    auto pl = CommandParser::parse("echo hello > out.txt");
    CHECK_FALSE(pl.redirect.active() == false);   // active
    CHECK_TRUE(pl.redirect.mode == Redirect::Mode::WRITE);
    STRCMP_EQUAL("out.txt", pl.redirect.path.c_str());
}

TEST(CommandParser, RedirectAppend)
{
    auto pl = CommandParser::parse("echo hi >> log.txt");
    CHECK_TRUE(pl.redirect.mode == Redirect::Mode::APPEND);
    STRCMP_EQUAL("log.txt", pl.redirect.path.c_str());
}

TEST(CommandParser, NoRedirectByDefault)
{
    auto pl = CommandParser::parse("echo hi");
    CHECK_FALSE(pl.redirect.active());
}

// ---- quoting --------------------------------------------------------------

TEST(CommandParser, DoubleQuotedArgWithSpaces)
{
    auto pl = CommandParser::parse("echo \"hello world\"");
    LONGS_EQUAL(2, static_cast<long>(pl.stages[0].args.size()));
    STRCMP_EQUAL("hello world", pl.stages[0].args[1].c_str());
}

TEST(CommandParser, SingleQuotedArgWithSpaces)
{
    auto pl = CommandParser::parse("echo 'hello world'");
    LONGS_EQUAL(2, static_cast<long>(pl.stages[0].args.size()));
    STRCMP_EQUAL("hello world", pl.stages[0].args[1].c_str());
}

TEST(CommandParser, BackslashEscapedSpace)
{
    auto pl = CommandParser::parse("echo hello\\ world");
    LONGS_EQUAL(2, static_cast<long>(pl.stages[0].args.size()));
    STRCMP_EQUAL("hello world", pl.stages[0].args[1].c_str());
}

// ---- pipe + redirect combined ---------------------------------------------

TEST(CommandParser, PipeAndRedirect)
{
    auto pl = CommandParser::parse("cat f | grep x > out");
    LONGS_EQUAL(2, static_cast<long>(pl.stages.size()));
    CHECK_TRUE(pl.redirect.active());
    STRCMP_EQUAL("out", pl.redirect.path.c_str());
}
