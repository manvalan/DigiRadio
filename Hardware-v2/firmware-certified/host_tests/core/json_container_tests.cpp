// uses-cert: stamp-file GOLD 1033-455C-173D-7C51
/// @file
/// Host tests of the JSON recogniser: objects, arrays and their limits.

#include <gtest/gtest.h>

#include "json_test_support.hpp"

namespace {

using core::json::SyntaxError;
using namespace core_test;

// uses-cert: stamp GOLD 3665-D705-B55E-A46A
TEST(JsonContainer, AcceptsObjectsAndArraysOfEveryValue)
{
    for (const char *text :
         {"{}", "[]", " { } ", " [ ] ", R"([1,"a",true])",
          R"({"a":1,"b":[],"c":{}})", " { \"a\" : [ null , -1.5 ] } ",
          R"([false,{"a":"}]"}])"}) {
        expectValid(text);
    }
}

// uses-cert: stamp GOLD 9822-E889-5C48-60E1
TEST(JsonContainer, RefusesMisplacedTokens)
{
    for (const char *text :
         {"[1,]", "[,1]", "[1 2]", "[1}", "{]", "]", "}", ",", "{1:2}",
          R"({"a" 1})", R"({"a":1,})", R"({,})", R"({"a"::1})",
          R"({"a":})", R"([]])"}) {
        expectRefused(text, SyntaxError::Unexpected);
    }
}

// uses-cert: stamp GOLD 4B74-E37E-D14D-7A25
TEST(JsonContainer, ReportsContainersThatEndTooSoon)
{
    for (const char *text : {"[", "{", "[1", "[1,", R"({"a")", R"({"a":)",
                             R"({"a":1)", R"({"a":1,)", "[[]"}) {
        expectRefused(text, SyntaxError::Truncated);
    }
}

// uses-cert: stamp GOLD 9A26-EBA6-8B1E-2837
TEST(JsonContainer, PassesOnTheFaultOfAnItem)
{
    expectRefused(R"(["\x"])", SyntaxError::BadEscape);
    expectRefused("{\"\xC0\":1}", SyntaxError::BadUtf8);
    expectRefused(R"({"a":tru1})", SyntaxError::Unexpected);
}

// uses-cert: stamp GOLD 93BB-9FE4-D296-1D85
TEST(JsonContainer, AcceptsTheDepthLimitAndRefusesOneMore)
{
    expectValid("[[[1]]]");
    expectValid(R"({"a":{"b":{"c":1}}})");
    expectValid("[[[],[]],[[]]]");
    expectRefused("[[[[]]]]", SyntaxError::TooDeep);
    expectRefused(R"({"a":{"b":{"c":{}}}})", SyntaxError::TooDeep);
}

// uses-cert: stamp GOLD CE45-EC6C-2075-2212
TEST(JsonContainer, AcceptsTheMemberLimitAndRefusesOneMore)
{
    expectValid("[1,2,3]");
    expectValid("[[1,2,3],[1,2,3],[1,2,3]]");
    expectValid(R"({"a":1,"b":2,"c":3})");
    expectRefused("[1,2,3,4]", SyntaxError::TooLarge);
    expectRefused(R"({"a":1,"b":2,"c":3,"d":4})", SyntaxError::TooLarge);
}

// uses-cert: stamp GOLD 167C-7D49-2CDC-F94E
TEST(JsonContainer, AllowsNoContainerAtDepthZero)
{
    const core::json::Limits flat{kTestLimits.maxBytes,
                                  core::json::NestingDepth::fixed(0),
                                  core::json::MemberCount::fixed(0)};
    EXPECT_TRUE(core::json::recognize("1", flat).has_value());
    const auto result = core::json::recognize("[]", flat);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), SyntaxError::TooDeep);
}

}  // namespace
