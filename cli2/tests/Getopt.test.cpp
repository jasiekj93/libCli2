/**
 * @file Getopt.test.cpp
 * @brief Unit tests for cli2::Getopt option parser.
 */

#include <initializer_list>

#include <libcli2/Getopt.hpp>
#include <libcli2/Arguments.hpp>

#include <CppUTest/TestHarness.h>

#include <CppUTest/TestHarness.h>

using cli2::Getopt;
using cli2::Arguments;

// Helper: build Arguments from C-string array
static Arguments makeArgs(std::initializer_list<const char*> list)
{
    Arguments args;
    for (auto* s : list)
        args.push_back(etl::string<64>(s));
    return args;
}

// ---------------------------------------------------------------------------

TEST_GROUP(Getopt) {};

// ---- No options -----------------------------------------------------------

TEST(Getopt, NoOptionsReturnsMinusOne)
{
    auto args = makeArgs({"prog"});
    Getopt opt(args, "lv");
    LONGS_EQUAL(-1, opt.next());
    LONGS_EQUAL(1, opt.optind());
}

// ---- Simple flags ---------------------------------------------------------

TEST(Getopt, SingleFlag)
{
    auto args = makeArgs({"prog", "-l"});
    Getopt opt(args, "l");
    LONGS_EQUAL('l', opt.next());
    LONGS_EQUAL(-1,  opt.next());
    LONGS_EQUAL(2,   opt.optind());
}

TEST(Getopt, TwoSeparateFlags)
{
    auto args = makeArgs({"prog", "-l", "-a"});
    Getopt opt(args, "la");
    LONGS_EQUAL('l', opt.next());
    LONGS_EQUAL('a', opt.next());
    LONGS_EQUAL(-1,  opt.next());
    LONGS_EQUAL(3,   opt.optind());
}

TEST(Getopt, GroupedFlags)
{
    auto args = makeArgs({"prog", "-la"});
    Getopt opt(args, "la");
    LONGS_EQUAL('l', opt.next());
    LONGS_EQUAL('a', opt.next());
    LONGS_EQUAL(-1,  opt.next());
    LONGS_EQUAL(2,   opt.optind());
}

// ---- Flag with argument ---------------------------------------------------

TEST(Getopt, FlagWithSeparateArg)
{
    auto args = makeArgs({"prog", "-o", "outfile"});
    Getopt opt(args, "o:");
    LONGS_EQUAL('o', opt.next());
    STRCMP_EQUAL("outfile", opt.getOptarg().data());
    LONGS_EQUAL(-1, opt.next());
}

TEST(Getopt, FlagWithAttachedArg)
{
    auto args = makeArgs({"prog", "-ooutfile"});
    Getopt opt(args, "o:");
    LONGS_EQUAL('o', opt.next());
    STRCMP_EQUAL("outfile", opt.getOptarg().data());
}

// ---- Unknown flag ---------------------------------------------------------

TEST(Getopt, UnknownFlagReturnsQuestionMark)
{
    auto args = makeArgs({"prog", "-z"});
    Getopt opt(args, "lv");
    LONGS_EQUAL('?', opt.next());
}

// ---- End of options -------------------------------------------------------

TEST(Getopt, DoubleDashEndsOptions)
{
    auto args = makeArgs({"prog", "--", "-l"});
    Getopt opt(args, "l");
    LONGS_EQUAL(-1, opt.next());
    LONGS_EQUAL(2, opt.optind());
}

// ---- Non-option operands --------------------------------------------------

TEST(Getopt, OpindPointsToFirstOperand)
{
    auto args = makeArgs({"prog", "-l", "file1", "file2"});
    Getopt opt(args, "la");
    opt.next();
    opt.next();
    LONGS_EQUAL(2, opt.optind());
}

TEST(Getopt, NonoptionStopsIteration)
{
    auto args = makeArgs({"prog", "file.txt"});
    Getopt opt(args, "l");
    LONGS_EQUAL(-1, opt.next());
    LONGS_EQUAL(1, opt.optind());
}

// ---- Mixed scenario -------------------------------------------------------

TEST(Getopt, FlagsAndOperands)
{
    auto args = makeArgs({"prog", "-l", "-a", "dir1", "dir2"});
    Getopt opt(args, "la");
    bool l = false, a = false;
    int c;
    while ((c = opt.next()) != -1)
    {
        if (c == 'l') l = true;
        if (c == 'a') a = true;
    }
    CHECK_TRUE(l);
    CHECK_TRUE(a);
    LONGS_EQUAL(3, opt.optind());
}
