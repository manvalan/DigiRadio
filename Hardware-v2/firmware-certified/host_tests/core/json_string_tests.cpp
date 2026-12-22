// uses-cert: stamp-file GOLD 8354-9E9B-065A-6A6C
/// @file
/// Host tests of the JSON recogniser: strings, escapes and UTF-8.

#include <string_view>

#include <gtest/gtest.h>

#include "json_test_support.hpp"

namespace {

using core::json::SyntaxError;
using std::string_view_literals::operator""sv;
using namespace core_test;

// uses-cert: stamp GOLD E45B-5705-397C-A22F
TEST(JsonString, AcceptsPlainAndEveryOneLetterEscape)
{
    for (const char *text :
         {R"("")", R"("abc /")", R"("\"")", R"("\\")", R"("\/")",
          R"("\b")", R"("\f")", R"("\n")", R"("\r")", R"("\t")"}) {
        expectValid(text);
    }
}

// uses-cert: stamp GOLD D4C1-A83C-4F75-9391
TEST(JsonString, AcceptsUnicodeEscapesAndSurrogatePairs)
{
    for (const char *text :
         {R"("\u0041")", R"("\u00e9")", R"("\uFFFF")", R"("\u0001")",
          R"("\u0000")", R"("\uD800\uDC00")", R"("\uDBFF\uDFFF")",
          R"("\uD7FF\uE000")"}) {
        expectValid(text);
    }
}

// uses-cert: stamp GOLD 706B-8BD9-73B8-F652
TEST(JsonString, RefusesBadEscapes)
{
    for (const char *text :
         {R"("\x")", R"("\U0041")", R"("\u00G0")", R"("\u12")",
          R"("\u-001")", R"("\uD800")", R"("\uDC00")",
          R"("\uD800x")", R"("\uD800\n")", R"("\uD800\u0041")",
          R"("\uD800\uD800")"}) {
        expectRefused(text, SyntaxError::BadEscape);
    }
}

// uses-cert: stamp GOLD FD3E-C86F-BE30-30DE
TEST(JsonString, ReportsStringsThatEndTooSoon)
{
    for (const char *text : {R"(")", R"("abc)", R"("\)", R"("\")",
                             R"("\u00)", R"("\uD800)", R"("\uD800\)"}) {
        expectRefused(text, SyntaxError::Truncated);
    }
}

// uses-cert: stamp GOLD F2EA-3D38-79C2-1C6A
TEST(JsonString, RefusesRawControlCharacters)
{
    expectRefused("\"a\nb\"", SyntaxError::Unexpected);
    expectRefused("\"\x1F\"", SyntaxError::Unexpected);
    expectRefused("\"\0\""sv, SyntaxError::Unexpected);
    expectValid("\"\x20\x7F\"");
}

// uses-cert: stamp GOLD E71D-9EBE-A9ED-CEEE
TEST(JsonString, AcceptsTheEndsOfEveryUtf8Form)
{
    for (const char *text :
         {"\"\xC2\x80\"", "\"\xDF\xBF\"", "\"\xE0\xA0\x80\"",
          "\"\xED\x9F\xBF\"", "\"\xEE\x80\x80\"", "\"\xF0\x90\x80\x80\"",
          "\"\xF4\x8F\xBF\xBF\""}) {
        expectValid(text);
    }
}

// uses-cert: stamp GOLD D101-A85D-A433-F9D6
TEST(JsonString, RefusesMalformedUtf8)
{
    for (const char *text :
         {"\"\x80\"", "\"\xC0\xAF\"", "\"\xC1\xBF\"", "\"\xE0\x9F\xBF\"",
          "\"\xF0\x8F\xBF\xBF\"", "\"\xED\xA0\x80\"",
          "\"\xF4\x90\x80\x80\"", "\"\xF5\x80\x80\x80\"", "\"\xC2\"",
          "\"\xE2\x82\"", "\"\xE2\x82\x41\"", "\"\xC2"}) {
        expectRefused(text, SyntaxError::BadUtf8);
    }
}

}  // namespace
