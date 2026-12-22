// uses-cert: stamp-file GOLD 3850-51E6-A604-49B6
/// @file
/// Host tests of the JSON recogniser: names used twice in one object.

#include <gtest/gtest.h>

#include "json_test_support.hpp"

namespace {

using core::json::SyntaxError;
using namespace core_test;

// uses-cert: stamp GOLD 62E8-F610-3B10-B0D4
TEST(JsonDuplicate, RefusesANameUsedTwice)
{
    for (const char *text :
         {R"({"a":1,"a":2})", R"({"a":1,"b":2,"a":3})", R"({"":1,"":2})",
          R"([{"a":{},"a":[]}])", R"({"a":{"a":1},"b":2,"b":3})",
          R"({"a":"x}","b":["{"],"a":1})", R"({"a":1 , "a" :2})"}) {
        expectRefused(text, SyntaxError::DuplicateKey);
    }
}

// uses-cert: stamp GOLD 3788-FFDB-F03E-EE52
TEST(JsonDuplicate, ComparesTheCharactersAndNotTheirSpelling)
{
    for (const char *text :
         {R"({"a":1,"\u0061":2})", R"({"\/":1,"/":2})",
          R"({"\n":1,"\u000A":2})", "{\"\xC3\xA9\":1,\"\\u00E9\":2}",
          "{\"\xF0\x90\x80\x80\":1,\"\\uD800\\uDC00\":2}"}) {
        expectRefused(text, SyntaxError::DuplicateKey);
    }
}

// uses-cert: stamp GOLD 4E93-E9D1-3D2C-B14F
TEST(JsonDuplicate, AcceptsTheSameNameInDifferentObjects)
{
    for (const char *text :
         {R"({"a":{"a":1}})", R"([{"a":1},{"a":1}])",
          R"({"a":{"b":1},"b":2})", R"({"a":"b","b":"a"})",
          R"({"a":["b"],"b":1})", R"({"a":1,"A":2})", R"({"a":1,"ab":2})",
          R"({"ab":1,"a":2})", R"({"a\"":1,"a":2})"}) {
        expectValid(text);
    }
}

}  // namespace
