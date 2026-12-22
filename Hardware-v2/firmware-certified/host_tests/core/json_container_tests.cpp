// uses-cert: stamp-file GOLD 15AE-67CF-36C5-EC11
/// @file
/// Host tests of the JSON recogniser: objects, arrays and their limits.

#include <gtest/gtest.h>

#include "json_test_support.hpp"

namespace {

using core::json::SyntaxError;
using namespace core_test;

// uses-cert: stamp GOLD 96AB-23FC-EAB5-2AFC
TEST(JsonContainer, AcceptsObjectsAndArraysOfEveryValue)
{
    for (const char *text :
         {"{}", "[]", " { } ", " [ ] ", R"([1,"a",true])",
          R"({"a":1,"b":[],"c":{}})", " { \"a\" : [ null , -1.5 ] } ",
          R"([false,{"a":"}]"}])"}) {
        expectValid(text);
    }
}

// uses-cert: stamp GOLD BBEF-7F6D-404F-BB65
TEST(JsonContainer, RefusesMisplacedTokens)
{
    for (const char *text :
         {"[1,]", "[,1]", "[1 2]", "[1}", "{]", "]", "}", ",", "{1:2}",
          R"({"a" 1})", R"({"a":1,})", R"({,})", R"({"a"::1})",
          R"({"a":})", R"([]])"}) {
        expectRefused(text, SyntaxError::Unexpected);
    }
}

// uses-cert: stamp GOLD 4D81-9417-9453-2F19
TEST(JsonContainer, ReportsContainersThatEndTooSoon)
{
    for (const char *text : {"[", "{", "[1", "[1,", R"({"a")", R"({"a":)",
                             R"({"a":1)", R"({"a":1,)", "[[]"}) {
        expectRefused(text, SyntaxError::Truncated);
    }
}

// uses-cert: stamp GOLD 84A3-F992-F89D-47C4
TEST(JsonContainer, PassesOnTheFaultOfAnItem)
{
    expectRefused(R"(["\x"])", SyntaxError::BadEscape);
    expectRefused("{\"\xC0\":1}", SyntaxError::BadUtf8);
    expectRefused(R"({"a":tru1})", SyntaxError::Unexpected);
}

// uses-cert: stamp GOLD 47DD-11F2-8651-484D
TEST(JsonContainer, AcceptsTheDepthLimitAndRefusesOneMore)
{
    expectValid("[[[1]]]");
    expectValid(R"({"a":{"b":{"c":1}}})");
    expectValid("[[[],[]],[[]]]");
    expectRefused("[[[[]]]]", SyntaxError::TooDeep);
    expectRefused(R"({"a":{"b":{"c":{}}}})", SyntaxError::TooDeep);
}

// uses-cert: stamp GOLD 0FFB-B3BD-6663-EA15
TEST(JsonContainer, AcceptsTheMemberLimitAndRefusesOneMore)
{
    expectValid("[1,2,3]");
    expectValid("[[1,2,3],[1,2,3],[1,2,3]]");
    expectValid(R"({"a":1,"b":2,"c":3})");
    expectRefused("[1,2,3,4]", SyntaxError::TooLarge);
    expectRefused(R"({"a":1,"b":2,"c":3,"d":4})", SyntaxError::TooLarge);
}

// uses-cert: stamp GOLD 5C91-5AC8-A56D-779D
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
