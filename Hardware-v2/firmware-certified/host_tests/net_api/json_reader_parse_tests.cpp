// uses-cert: stamp-file GOLD 13A8-856A-E603-4AE1
/// @file
/// What JsonReader::parse accepts and refuses.

#include <gtest/gtest.h>

#include <cstddef>
#include <initializer_list>
#include <string>
#include <string_view>

#include "api/json_reader.hpp"
#include "api_test_constants.hpp"
#include "boot/byte_size.hpp"

namespace {

using api::ApiError;
using api::JsonReader;

/// The error of a parse that must fail.
// uses-cert: stamp GOLD 24FD-1443-C554-BE92
ApiError refusalOf(std::string_view text)
{
    const auto parsed = JsonReader::parse(text);
    EXPECT_FALSE(parsed.has_value()) << text;
    return parsed ? ApiError::MissingField : parsed.error();
}

/// An object whose member nests arrays to the wanted total depth.
// uses-cert: stamp GOLD B907-5FC5-6E53-FF0C
std::string nestedToDepth(std::size_t depth)
{
    return "{\"a\":" + std::string(depth - 1, '[') +
           std::string(depth - 1, ']') + "}";
}

/// An object with the wanted number of distinct members.
// uses-cert: stamp GOLD 2A53-C8EC-7047-9EB0
std::string objectWithMembers(std::size_t count)
{
    std::string text = "{";
    for (std::size_t index = 0; index < count; ++index) {
        text += (index == 0 ? "\"k" : ",\"k") + std::to_string(index);
        text += "\":0";
    }
    return text + "}";
}

/// An object whose member is a string of the given bytes.
// uses-cert: stamp GOLD 67F2-4ACE-AB49-BA49
std::string objectWithText(std::string_view bytes)
{
    return "{\"a\":\"" + std::string(bytes) + "\"}";
}

/// Checks that a string of each of the byte sequences is refused.
// uses-cert: stamp GOLD 1E40-43EE-A056-9D2E
void expectRefusedBytes(std::initializer_list<std::string_view> sequences)
{
    for (const std::string_view bytes : sequences) {
        EXPECT_EQ(refusalOf(objectWithText(bytes)), ApiError::InvalidJson);
    }
}

/// A valid body padded with spaces to the wanted size.
// uses-cert: stamp GOLD FA3C-352A-2A32-A5BB
std::string bodyOfSize(std::size_t size)
{
    return "{}" + std::string(size - 2, ' ');
}

// uses-cert: stamp GOLD E299-41E4-F502-116D
TEST(JsonReaderParse, AcceptsAnEmptyObject)
{
    EXPECT_TRUE(JsonReader::parse("{}").has_value());
}

// uses-cert: stamp GOLD A0AF-D348-DE96-4CF4
TEST(JsonReaderParse, AcceptsWhitespaceAndNewlines)
{
    EXPECT_TRUE(
        JsonReader::parse(" \r\n{\t\"a\" :\n1 , \"b\": [ 1 , 2 ] }\n"));
}

// uses-cert: stamp GOLD 92B0-0F90-A962-6890
TEST(JsonReaderParse, AcceptsEveryKindOfValue)
{
    EXPECT_TRUE(JsonReader::parse(
        R"({"s":"x","n":-1.5e+2,"t":true,"f":false,"z":null,"o":{},"a":[]})"));
}

// uses-cert: stamp GOLD 3E4D-5A08-39C9-FF16
TEST(JsonReaderParse, RefusesADuplicateKey)
{
    EXPECT_EQ(refusalOf(R"({"a":1,"a":2})"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 46D0-2E4C-32D1-071E
TEST(JsonReaderParse, RefusesADuplicateKeyInANestedObject)
{
    EXPECT_EQ(refusalOf(R"({"o":{"a":1,"a":2}})"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD E338-ACCB-FDF8-1D41
TEST(JsonReaderParse, RefusesATrailingCommaInAnObject)
{
    EXPECT_EQ(refusalOf(R"({"a":1,})"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 2D83-639D-7750-A1AE
TEST(JsonReaderParse, RefusesATrailingCommaInAnArray)
{
    EXPECT_EQ(refusalOf(R"({"a":[1,]})"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 1EAF-B110-E8EA-0924
TEST(JsonReaderParse, RefusesEveryTruncation)
{
    const std::string whole = R"({"a":"x\n","b":[true,{"c":-1.5e2}]})";
    for (std::size_t length = 0; length < whole.size(); ++length) {
        EXPECT_EQ(refusalOf(whole.substr(0, length)), ApiError::InvalidJson);
    }
}

// uses-cert: stamp GOLD AAC5-C70C-663F-7DA7
TEST(JsonReaderParse, RefusesGarbageAfterTheClosingBrace)
{
    EXPECT_EQ(refusalOf("{} x"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 503C-CDF5-71A0-9F4A
TEST(JsonReaderParse, RefusesATopLevelThatIsNotAnObject)
{
    EXPECT_EQ(refusalOf("[1]"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 8B0C-AEE3-4519-1BBC
TEST(JsonReaderParse, RefusesMalformedNumbers)
{
    for (const char *text : {"{\"a\":01}", "{\"a\":1.}", "{\"a\":.1}",
                             "{\"a\":-}", "{\"a\":1e}", "{\"a\":+1}"}) {
        EXPECT_EQ(refusalOf(text), ApiError::InvalidJson);
    }
}

// uses-cert: stamp GOLD 4F9A-FFC1-6CBC-E1B9
TEST(JsonReaderParse, RefusesBadStrings)
{
    for (const char *text :
         {R"({"a":"\x"})", R"({"a":"\u12"})", R"({"a":"\u12g4"})",
          "{\"a\":\"\n\"}", R"({a:1})", R"({"a" 1})"}) {
        EXPECT_EQ(refusalOf(text), ApiError::InvalidJson);
    }
}

// uses-cert: stamp GOLD 338A-695D-A0EC-F88C
TEST(JsonReaderParse, RefusesASurrogate)
{
    EXPECT_EQ(refusalOf(R"({"a":"\ud83d\ude00"})"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 634B-D653-7877-4B67
TEST(JsonReaderParse, RefusesAnEscapedNulCharacter)
{
    for (const char *text : {R"({"a":"\u0000"})", R"({"a":"x\u0000y"})",
                             R"({"\u0000":1})", R"({"a":["\u0000"]})"}) {
        EXPECT_EQ(refusalOf(text), ApiError::InvalidJson) << text;
    }
}

// uses-cert: stamp GOLD 073D-EC70-53FA-46C4
TEST(JsonReaderParse, AcceptsTheLimitsOfEveryUtf8Form)
{
    for (const std::string_view bytes :
         {"\xC2\x80", "\xDF\xBF", "\xE0\xA0\x80", "\xE1\x80\x80",
          "\xEC\xBF\xBF", "\xED\x9F\xBF", "\xEE\x80\x80",
          "\xEF\xBF\xBF", "\xF0\x90\x80\x80", "\xF1\x80\x80\x80",
          "\xF3\xBF\xBF\xBF", "\xF4\x8F\xBF\xBF"}) {
        const std::string text = objectWithText(bytes);
        EXPECT_TRUE(JsonReader::parse(std::string_view(text)).has_value())
            << text;
    }
}

// uses-cert: stamp GOLD C0AF-7772-072F-DA76
TEST(JsonReaderParse, RefusesALoneContinuationByte)
{
    expectRefusedBytes({"\x80", "a\xBF", "\xC3\xA9\x80"});
}

// uses-cert: stamp GOLD 31B4-F7A3-A956-82B2
TEST(JsonReaderParse, RefusesAnOverlongSequence)
{
    expectRefusedBytes({"\xC0\x80", "\xC1\xBF", "\xE0\x9F\xBF",
                        "\xF0\x8F\xBF\xBF"});
}

// uses-cert: stamp GOLD FDCB-40FE-7AF3-CEAD
TEST(JsonReaderParse, RefusesATruncatedSequence)
{
    expectRefusedBytes({"\xC3", "\xC3z", "\xE2\x82", "\xF0\x9F\x98",
                        "\xE2\x82\xC3\xA9", "\xC3\\n"});
}

// uses-cert: stamp GOLD 3D31-33E2-C5D6-95A8
TEST(JsonReaderParse, RefusesAnEncodedSurrogate)
{
    expectRefusedBytes({"\xED\xA0\x80", "\xED\xBF\xBF"});
}

// uses-cert: stamp GOLD C1C5-7794-1CBD-8983
TEST(JsonReaderParse, RefusesACodePointPastTheLast)
{
    expectRefusedBytes({"\xF4\x90\x80\x80", "\xF5\x80\x80\x80",
                        "\xFE", "\xFF"});
}

// uses-cert: stamp GOLD EF3A-76BB-4157-17E0
TEST(JsonReaderParse, RefusesBadUtf8InAMemberName)
{
    EXPECT_EQ(refusalOf("{\"\xC3\":1}"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 9AAC-F27F-260D-CA9B
TEST(JsonReaderParse, AcceptsTheDeepestNesting)
{
    EXPECT_TRUE(
        JsonReader::parse(std::string_view(
            nestedToDepth(api_test::kDeepestAccepted))).has_value());
}

// uses-cert: stamp GOLD 9667-4D52-AE9C-CDFA
TEST(JsonReaderParse, RefusesDeeperNesting)
{
    EXPECT_EQ(refusalOf(nestedToDepth(api_test::kDeepestAccepted + 1)),
              ApiError::TooLarge);
}

// uses-cert: stamp GOLD 7529-88C7-F0FC-B182
TEST(JsonReaderParse, AcceptsTheMostMembers)
{
    const std::string text = objectWithMembers(api_test::kMostMembers);
    EXPECT_TRUE(JsonReader::parse(std::string_view(text)).has_value());
}

// uses-cert: stamp GOLD 28A4-BBD0-17AD-578B
TEST(JsonReaderParse, RefusesOneMemberTooMany)
{
    EXPECT_EQ(refusalOf(objectWithMembers(api_test::kMostMembers + 1)),
              ApiError::TooLarge);
}

// uses-cert: stamp GOLD 88FB-DE9B-FD14-C29D
TEST(JsonReaderParse, AcceptsTheLargestBody)
{
    const std::string text = bodyOfSize(api_test::kLargestBody);
    EXPECT_TRUE(JsonReader::parse(std::string_view(text)).has_value());
}

// uses-cert: stamp GOLD A2A5-20CC-493F-595F
TEST(JsonReaderParse, RefusesALargerBody)
{
    EXPECT_EQ(refusalOf(bodyOfSize(api_test::kLargestBody + 1)),
              ApiError::TooLarge);
}

}  // namespace

namespace {

/// True when a body of the size is read under the limit; a refusal must be
/// TooLarge.
// uses-cert: stamp GOLD 652D-B0E1-B2D3-92AD
bool readsUnder(std::size_t size, std::size_t limit)
{
    const std::string text = bodyOfSize(size);
    const auto parsed =
        JsonReader::parse(std::string_view(text), boot::byteSize(limit));
    EXPECT_TRUE(parsed.has_value() || parsed.error() == ApiError::TooLarge);
    return parsed.has_value();
}

}  // namespace

// uses-cert: stamp GOLD 66F6-C272-60B6-6ECC
TEST(JsonReaderParse, AcceptsABodyExactlyAtTheGivenLimit)
{
    EXPECT_TRUE(readsUnder(api_test::kSmallBodyLimit,
                           api_test::kSmallBodyLimit));
    EXPECT_TRUE(readsUnder(api_test::kLargeBodyLimit,
                           api_test::kLargeBodyLimit));
}

// uses-cert: stamp GOLD 0EF9-0057-603E-4ECC
TEST(JsonReaderParse, RefusesABodyOneByteOverTheGivenLimit)
{
    EXPECT_FALSE(readsUnder(api_test::kSmallBodyLimit + 1,
                            api_test::kSmallBodyLimit));
    EXPECT_FALSE(readsUnder(api_test::kLargeBodyLimit + 1,
                            api_test::kLargeBodyLimit));
}
