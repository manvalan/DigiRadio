// uses-cert: stamp-file GOLD 7C05-1AA1-0581-CFA3
/// @file
/// Host tests of the JSON recogniser: strings, escapes and UTF-8.

#include <string_view>

#include <gtest/gtest.h>

#include "json_test_support.hpp"

namespace {

using core::json::SyntaxError;
using std::string_view_literals::operator""sv;
using namespace core_test;

// uses-cert: stamp GOLD 29C1-DCAF-E7CA-95EA
TEST(JsonString, AcceptsPlainAndEveryOneLetterEscape)
{
    for (const char *text :
         {R"("")", R"("abc /")", R"("\"")", R"("\\")", R"("\/")",
          R"("\b")", R"("\f")", R"("\n")", R"("\r")", R"("\t")"}) {
        expectValid(text);
    }
}

// uses-cert: stamp GOLD 080F-3CA8-6CFC-D352
TEST(JsonString, AcceptsUnicodeEscapesAndSurrogatePairs)
{
    for (const char *text :
         {R"("\u0041")", R"("\u00e9")", R"("\uFFFF")", R"("\u0001")",
          R"("\u0000")", R"("\uD800\uDC00")", R"("\uDBFF\uDFFF")",
          R"("\uD7FF\uE000")"}) {
        expectValid(text);
    }
}

// uses-cert: stamp GOLD 8198-33A2-4A1D-88C4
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

// uses-cert: stamp GOLD 855D-07E5-DFC5-1FDC
TEST(JsonString, ReportsStringsThatEndTooSoon)
{
    for (const char *text : {R"(")", R"("abc)", R"("\)", R"("\")",
                             R"("\u00)", R"("\uD800)", R"("\uD800\)"}) {
        expectRefused(text, SyntaxError::Truncated);
    }
}

// uses-cert: stamp GOLD 57FD-CA6E-B5AD-EFDB
TEST(JsonString, RefusesRawControlCharacters)
{
    expectRefused("\"a\nb\"", SyntaxError::Unexpected);
    expectRefused("\"\x1F\"", SyntaxError::Unexpected);
    expectRefused("\"\0\""sv, SyntaxError::Unexpected);
    expectValid("\"\x20\x7F\"");
}

// uses-cert: stamp GOLD DC8D-6325-B9D0-7DF5
TEST(JsonString, AcceptsTheEndsOfEveryUtf8Form)
{
    for (const char *text :
         {"\"\xC2\x80\"", "\"\xDF\xBF\"", "\"\xE0\xA0\x80\"",
          "\"\xED\x9F\xBF\"", "\"\xEE\x80\x80\"", "\"\xF0\x90\x80\x80\"",
          "\"\xF4\x8F\xBF\xBF\""}) {
        expectValid(text);
    }
}

// uses-cert: stamp GOLD 268E-0171-395A-FAEF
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
