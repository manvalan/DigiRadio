// uses-cert: stamp-file GOLD 6375-EF04-2A5F-213C
/// @file
/// Host tests of the JSON recogniser: words, numbers, spaces and size.

#include <string>

#include <gtest/gtest.h>

#include "json_test_support.hpp"

namespace {

using core::json::SyntaxError;
using namespace core_test;

// uses-cert: stamp GOLD C90B-E519-DB8D-15B7
TEST(JsonScalar, AcceptsEveryWordAndSurroundingSpaces)
{
    expectValid("true");
    expectValid("false");
    expectValid("null");
    expectValid(" \t\r\nnull \t\r\n");
}

// uses-cert: stamp GOLD 1BB8-2620-A232-6D80
TEST(JsonScalar, AcceptsEveryShapeOfNumber)
{
    for (const char *text : {"0", "-0", "7", "120", "-12.50", "1e5", "1E+05",
                             "2.5e-3", "0.0"}) {
        expectValid(text);
    }
}

// uses-cert: stamp GOLD 5A2B-2F3A-517C-36D7
TEST(JsonScalar, RefusesMalformedNumbersAndWords)
{
    for (const char *text : {"01", "-a", "1.e2", "+1", ".5", "tru1", "nul1",
                             "x", "\v1"}) {
        expectRefused(text, SyntaxError::Unexpected);
    }
}

// uses-cert: stamp GOLD 5C1E-C748-E838-5442
TEST(JsonScalar, ReportsTextThatEndsTooSoon)
{
    for (const char *text : {"", "  ", "-", "1.", "1e", "1e+", "t", "fals"}) {
        expectRefused(text, SyntaxError::Truncated);
    }
}

// uses-cert: stamp GOLD 3A79-7D4D-D6D3-6B93
TEST(JsonScalar, RefusesAnythingAfterTheValue)
{
    expectRefused("true false", SyntaxError::Unexpected);
    expectRefused("1,", SyntaxError::Unexpected);
    expectRefused("null}", SyntaxError::Unexpected);
    expectRefused(std::string_view("1\0", 2), SyntaxError::Unexpected);
}

// uses-cert: stamp GOLD 2F61-3713-FC9E-C981
TEST(JsonScalar, AcceptsTheSizeLimitAndRefusesOneByteMore)
{
    std::string text(static_cast<std::size_t>(kRoomyBytes), ' ');
    text.back() = '1';
    expectValid(text);
    text.push_back(' ');
    expectRefused(text, SyntaxError::TooLarge);
}

}  // namespace
