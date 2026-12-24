// uses-cert: stamp-file GOLD 8158-8EEE-25D2-D677
/// @file
/// Host tests of the JSON recogniser: words, numbers, spaces and size.

#include <string>

#include <gtest/gtest.h>

#include "json_test_support.hpp"

namespace {

using core::json::SyntaxError;
using namespace core_test;

// uses-cert: stamp GOLD F241-B47D-DB9E-DFE2
TEST(JsonScalar, AcceptsEveryWordAndSurroundingSpaces)
{
    expectValid("true");
    expectValid("false");
    expectValid("null");
    expectValid(" \t\r\nnull \t\r\n");
}

// uses-cert: stamp GOLD CE8F-129C-CBF2-0BC4
TEST(JsonScalar, AcceptsEveryShapeOfNumber)
{
    for (const char *text : {"0", "-0", "7", "120", "-12.50", "1e5", "1E+05",
                             "2.5e-3", "0.0"}) {
        expectValid(text);
    }
}

// uses-cert: stamp GOLD C3F6-F623-BEC0-A37E
TEST(JsonScalar, RefusesMalformedNumbersAndWords)
{
    for (const char *text : {"01", "-a", "1.e2", "+1", ".5", "tru1", "nul1",
                             "x", "\v1"}) {
        expectRefused(text, SyntaxError::Unexpected);
    }
}

// uses-cert: stamp GOLD 3602-34E1-2276-B7FF
TEST(JsonScalar, ReportsTextThatEndsTooSoon)
{
    for (const char *text : {"", "  ", "-", "1.", "1e", "1e+", "t", "fals"}) {
        expectRefused(text, SyntaxError::Truncated);
    }
}

// uses-cert: stamp GOLD 8F4E-44F1-BBBA-1499
TEST(JsonScalar, RefusesAnythingAfterTheValue)
{
    expectRefused("true false", SyntaxError::Unexpected);
    expectRefused("1,", SyntaxError::Unexpected);
    expectRefused("null}", SyntaxError::Unexpected);
    expectRefused(std::string_view("1\0", 2), SyntaxError::Unexpected);
}

// uses-cert: stamp GOLD 9106-39B2-9ABA-9A09
TEST(JsonScalar, AcceptsTheSizeLimitAndRefusesOneByteMore)
{
    std::string text(static_cast<std::size_t>(kRoomyBytes), ' ');
    text.back() = '1';
    expectValid(text);
    text.push_back(' ');
    expectRefused(text, SyntaxError::TooLarge);
}

}  // namespace
