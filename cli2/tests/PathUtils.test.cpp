/**
 * @file PathUtils.test.cpp
 * @brief Unit tests for cli2::internal::PathUtils.
 */

#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/Configuration.hpp>

#include <CppUTest/TestHarness.h>

using cli2::internal::PathUtils;
using cli2::Path;

// ---------------------------------------------------------------------------

TEST_GROUP(PathUtils) {};

// ---- resolve --------------------------------------------------------------

TEST(PathUtils, ResolveAbsolutePathUnchanged)
{
    Path result;
    PathUtils::resolve("/cwd", "/etc/conf", result);
    STRCMP_EQUAL("/etc/conf", result.c_str());
}

TEST(PathUtils, ResolveRelativeToRoot)
{
    Path result;
    PathUtils::resolve("/", "foo", result);
    STRCMP_EQUAL("/foo", result.c_str());
}

TEST(PathUtils, ResolveRelativeToCwd)
{
    Path result;
    PathUtils::resolve("/home/user", "docs", result);
    STRCMP_EQUAL("/home/user/docs", result.c_str());
}

TEST(PathUtils, ResolveEmptyInputReturnsCwd)
{
    Path result;
    PathUtils::resolve("/home/user", "", result);
    STRCMP_EQUAL("/home/user", result.c_str());
}

TEST(PathUtils, ResolveDot)
{
    Path result;
    PathUtils::resolve("/home/user", ".", result);
    STRCMP_EQUAL("/home/user", result.c_str());
}

TEST(PathUtils, ResolveDotDot)
{
    Path result;
    PathUtils::resolve("/home/user", "..", result);
    STRCMP_EQUAL("/home", result.c_str());
}

TEST(PathUtils, ResolveDotDotAtRoot)
{
    Path result;
    PathUtils::resolve("/", "..", result);
    STRCMP_EQUAL("/", result.c_str());
}

TEST(PathUtils, ResolveDotDotInPath)
{
    Path result;
    PathUtils::resolve("/home/user", "docs/../pics", result);
    STRCMP_EQUAL("/home/user/pics", result.c_str());
}

TEST(PathUtils, ResolveMultipleLevelsUp)
{
    Path result;
    PathUtils::resolve("/a/b/c", "../../x", result);
    STRCMP_EQUAL("/a/x", result.c_str());
}

// ---- normalise ------------------------------------------------------------

TEST(PathUtils, NormaliseDoubleSlash)
{
    char buf[] = "/home//user";
    PathUtils::normalise(buf);
    STRCMP_EQUAL("/home/user", buf);
}

TEST(PathUtils, NormaliseDotSegment)
{
    char buf[] = "/a/./b";
    PathUtils::normalise(buf);
    STRCMP_EQUAL("/a/b", buf);
}

TEST(PathUtils, NormaliseDotDotSegment)
{
    char buf[] = "/a/b/../c";
    PathUtils::normalise(buf);
    STRCMP_EQUAL("/a/c", buf);
}

TEST(PathUtils, NormaliseTrailingSlash)
{
    char buf[] = "/home/user/";
    PathUtils::normalise(buf);
    // trailing slash removed (except root)
    STRCMP_EQUAL("/home/user", buf);
}

TEST(PathUtils, NormaliseRoot)
{
    char buf[] = "/";
    PathUtils::normalise(buf);
    STRCMP_EQUAL("/", buf);
}

// ---- basename -------------------------------------------------------------

TEST(PathUtils, BasenameSimple)
{
    auto b = PathUtils::basename("/home/user/file.txt");
    STRCMP_EQUAL("file.txt", b.data());
}

TEST(PathUtils, BasenameRootFile)
{
    auto b = PathUtils::basename("/file");
    STRCMP_EQUAL("file", b.data());
}

TEST(PathUtils, BasenameRootOnly)
{
    auto b = PathUtils::basename("/");
    CHECK_TRUE(b.empty() or b == "/");
}

TEST(PathUtils, BasenameNoSlash)
{
    auto b = PathUtils::basename("justname");
    STRCMP_EQUAL("justname", b.data());
}
