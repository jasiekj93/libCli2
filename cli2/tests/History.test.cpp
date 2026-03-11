/**
 * @file History.test.cpp
 * @brief Unit tests for cli2::internal::History command ring buffer.
 */

#include <cstdio>

#include <libcli2/internal/History.hpp>

#include <CppUTest/TestHarness.h>

using cli2::internal::History;

// ---------------------------------------------------------------------------

TEST_GROUP(History)
{
    History hist;

    void setup()    override { hist.clear(); }
    void teardown() override {}
};

// ---- push / size ----------------------------------------------------------

TEST(History, EmptyOnConstruction)
{
    LONGS_EQUAL(0, static_cast<long>(hist.size()));
}

TEST(History, PushIncreasesSize)
{
    hist.push("cmd1");
    LONGS_EQUAL(1, static_cast<long>(hist.size()));
    hist.push("cmd2");
    LONGS_EQUAL(2, static_cast<long>(hist.size()));
}

TEST(History, PushIgnoresEmptyLine)
{
    hist.push("");
    LONGS_EQUAL(0, static_cast<long>(hist.size()));
}

TEST(History, PushIgnoresDuplicate)
{
    hist.push("dup");
    hist.push("dup");
    LONGS_EQUAL(1, static_cast<long>(hist.size()));
}

TEST(History, PushAllowsNonConsecutiveDuplicate)
{
    hist.push("a");
    hist.push("b");
    hist.push("a");   // same as first but not consecutive
    LONGS_EQUAL(3, static_cast<long>(hist.size()));
}

// ---- older / newer navigation --------------------------------------------

TEST(History, OlderOnEmptyHistoryReturnsNull)
{
    POINTERS_EQUAL(nullptr, hist.older());
}

TEST(History, OlderReturnsLatestEntry)
{
    hist.push("cmd1");
    hist.push("cmd2");
    const char* e = hist.older();
    STRCMP_EQUAL("cmd2", e);
}

TEST(History, OlderTwiceReturnsPreviousEntry)
{
    hist.push("first");
    hist.push("second");
    hist.older();              // "second"
    const char* e = hist.older();
    STRCMP_EQUAL("first", e);
}

TEST(History, OlderAtOldestReturnsNull)
{
    hist.push("only");
    hist.older();              // "only"
    POINTERS_EQUAL(nullptr, hist.older());
}

TEST(History, NewerAfterOlderReturnsLater)
{
    hist.push("first");
    hist.push("second");
    hist.older();   // "second"
    hist.older();   // "first"
    const char* e = hist.newer();
    STRCMP_EQUAL("second", e);
}

TEST(History, NewerAtNewestReturnsNull)
{
    hist.push("cmd");
    hist.older();   // "cmd"
    POINTERS_EQUAL(nullptr, hist.newer());
}

TEST(History, NewerBeforeNavigationReturnsNull)
{
    hist.push("cmd");
    POINTERS_EQUAL(nullptr, hist.newer());
}

// ---- resetCursor ----------------------------------------------------------

TEST(History, ResetCursorStopsNavigation)
{
    hist.push("a");
    hist.push("b");
    hist.older();
    hist.resetCursor();
    // After reset, older() should start from the newest again
    const char* e = hist.older();
    STRCMP_EQUAL("b", e);
}

// ---- clear----------------------------------------------------------------

TEST(History, ClearResetsSize)
{
    hist.push("a");
    hist.push("b");
    hist.clear();
    LONGS_EQUAL(0, static_cast<long>(hist.size()));
    POINTERS_EQUAL(nullptr, hist.older());
}

// ---- capacity wrap-around ------------------------------------------------

TEST(History, WrapAroundCapacity)
{
    // Push more entries than CAPACITY
    static constexpr size_t N = cli2::Configuration::MAX_HISTORY_ENTRIES + 3;
    for (size_t i = 0; i < N; ++i)
    {
        char buf[32];
        snprintf(buf, sizeof(buf), "cmd%zu", i);
        hist.push(buf);
    }

    // Size should be capped at CAPACITY
    CHECK_TRUE(hist.size() <= cli2::Configuration::MAX_HISTORY_ENTRIES);

    // Most recent should still be accessible
    const char* latest = hist.older();
    CHECK_TRUE(latest != nullptr);

    char expected[32];
    snprintf(expected, sizeof(expected), "cmd%zu", N - 1);
    STRCMP_EQUAL(expected, latest);
}
