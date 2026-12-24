// uses-cert: stamp-file GOLD 8FC6-34F2-A57E-5ABD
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
// uses-cert: stamp GOLD 566A-F69F-EE50-1D0E
ApiError refusalOf(std::string_view text)
{
    const auto parsed = JsonReader::parse(text);
    EXPECT_FALSE(parsed.has_value()) << text;
    return parsed ? ApiError::MissingField : parsed.error();
}

/// An object whose member nests arrays to the wanted total depth.
// uses-cert: stamp GOLD F786-6C42-6E4A-6C71
std::string nestedToDepth(std::size_t depth)
{
    return "{\"a\":" + std::string(depth - 1, '[') +
           std::string(depth - 1, ']') + "}";
}

/// An object with the wanted number of distinct members.
// uses-cert: stamp GOLD BC76-E8F6-D645-89CF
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
// uses-cert: stamp GOLD 9699-0040-1D5D-1933
std::string objectWithText(std::string_view bytes)
{
    return "{\"a\":\"" + std::string(bytes) + "\"}";
}

/// Checks that a string of each of the byte sequences is refused.
// uses-cert: stamp GOLD 6604-4366-0E4C-60BD
void expectRefusedBytes(std::initializer_list<std::string_view> sequences)
{
    for (const std::string_view bytes : sequences) {
        EXPECT_EQ(refusalOf(objectWithText(bytes)), ApiError::InvalidJson);
    }
}

/// A valid body padded with spaces to the wanted size.
// uses-cert: stamp GOLD 9BD4-6B27-886E-46FC
std::string bodyOfSize(std::size_t size)
{
    return "{}" + std::string(size - 2, ' ');
}

// uses-cert: stamp GOLD 4E0F-6F88-E640-3724
TEST(JsonReaderParse, AcceptsAnEmptyObject)
{
    EXPECT_TRUE(JsonReader::parse("{}").has_value());
}

// uses-cert: stamp GOLD 085C-8862-B09C-AFF1
TEST(JsonReaderParse, AcceptsWhitespaceAndNewlines)
{
    EXPECT_TRUE(
        JsonReader::parse(" \r\n{\t\"a\" :\n1 , \"b\": [ 1 , 2 ] }\n"));
}

// uses-cert: stamp GOLD BE6F-0EFC-14C2-033D
TEST(JsonReaderParse, AcceptsEveryKindOfValue)
{
    EXPECT_TRUE(JsonReader::parse(
        R"({"s":"x","n":-1.5e+2,"t":true,"f":false,"z":null,"o":{},"a":[]})"));
}

// uses-cert: stamp GOLD F150-0EA0-2799-2E77
TEST(JsonReaderParse, RefusesADuplicateKey)
{
    EXPECT_EQ(refusalOf(R"({"a":1,"a":2})"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 0554-84C6-533E-83C9
TEST(JsonReaderParse, RefusesADuplicateKeyInANestedObject)
{
    EXPECT_EQ(refusalOf(R"({"o":{"a":1,"a":2}})"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 4234-E1CF-EFAE-9216
TEST(JsonReaderParse, RefusesATrailingCommaInAnObject)
{
    EXPECT_EQ(refusalOf(R"({"a":1,})"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD FD17-CB7F-0383-C6FE
TEST(JsonReaderParse, RefusesATrailingCommaInAnArray)
{
    EXPECT_EQ(refusalOf(R"({"a":[1,]})"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 7BB2-1D8E-ABD0-4FF8
TEST(JsonReaderParse, RefusesEveryTruncation)
{
    const std::string whole = R"({"a":"x\n","b":[true,{"c":-1.5e2}]})";
    for (std::size_t length = 0; length < whole.size(); ++length) {
        EXPECT_EQ(refusalOf(whole.substr(0, length)), ApiError::InvalidJson);
    }
}

// uses-cert: stamp GOLD 268E-B8B9-9118-7E4D
TEST(JsonReaderParse, RefusesGarbageAfterTheClosingBrace)
{
    EXPECT_EQ(refusalOf("{} x"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD 1717-F317-A4EC-FD58
TEST(JsonReaderParse, RefusesATopLevelThatIsNotAnObject)
{
    EXPECT_EQ(refusalOf("[1]"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD ED13-EE66-7193-FA67
TEST(JsonReaderParse, RefusesMalformedNumbers)
{
    for (const char *text : {"{\"a\":01}", "{\"a\":1.}", "{\"a\":.1}",
                             "{\"a\":-}", "{\"a\":1e}", "{\"a\":+1}"}) {
        EXPECT_EQ(refusalOf(text), ApiError::InvalidJson);
    }
}

// uses-cert: stamp GOLD 3166-DFD0-8903-77B4
TEST(JsonReaderParse, RefusesBadStrings)
{
    for (const char *text :
         {R"({"a":"\x"})", R"({"a":"\u12"})", R"({"a":"\u12g4"})",
          "{\"a\":\"\n\"}", R"({a:1})", R"({"a" 1})"}) {
        EXPECT_EQ(refusalOf(text), ApiError::InvalidJson);
    }
}

// uses-cert: stamp GOLD 812C-473A-D53A-5790
TEST(JsonReaderParse, RefusesASurrogate)
{
    EXPECT_EQ(refusalOf(R"({"a":"\ud83d\ude00"})"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD B8E3-0BD8-A752-9772
TEST(JsonReaderParse, RefusesAnEscapedNulCharacter)
{
    for (const char *text : {R"({"a":"\u0000"})", R"({"a":"x\u0000y"})",
                             R"({"\u0000":1})", R"({"a":["\u0000"]})"}) {
        EXPECT_EQ(refusalOf(text), ApiError::InvalidJson) << text;
    }
}

// uses-cert: stamp GOLD 3AA7-3549-9C30-39A3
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

// uses-cert: stamp GOLD 489D-E2C5-C5F6-1CC0
TEST(JsonReaderParse, RefusesALoneContinuationByte)
{
    expectRefusedBytes({"\x80", "a\xBF", "\xC3\xA9\x80"});
}

// uses-cert: stamp GOLD 0D25-69DF-A5F9-F61C
TEST(JsonReaderParse, RefusesAnOverlongSequence)
{
    expectRefusedBytes({"\xC0\x80", "\xC1\xBF", "\xE0\x9F\xBF",
                        "\xF0\x8F\xBF\xBF"});
}

// uses-cert: stamp GOLD 4B96-DCB2-AFCF-121B
TEST(JsonReaderParse, RefusesATruncatedSequence)
{
    expectRefusedBytes({"\xC3", "\xC3z", "\xE2\x82", "\xF0\x9F\x98",
                        "\xE2\x82\xC3\xA9", "\xC3\\n"});
}

// uses-cert: stamp GOLD 0979-49B4-E626-10D6
TEST(JsonReaderParse, RefusesAnEncodedSurrogate)
{
    expectRefusedBytes({"\xED\xA0\x80", "\xED\xBF\xBF"});
}

// uses-cert: stamp GOLD ECD2-4D1F-F0CD-E494
TEST(JsonReaderParse, RefusesACodePointPastTheLast)
{
    expectRefusedBytes({"\xF4\x90\x80\x80", "\xF5\x80\x80\x80",
                        "\xFE", "\xFF"});
}

// uses-cert: stamp GOLD E8B3-B844-D265-1428
TEST(JsonReaderParse, RefusesBadUtf8InAMemberName)
{
    EXPECT_EQ(refusalOf("{\"\xC3\":1}"), ApiError::InvalidJson);
}

// uses-cert: stamp GOLD CDE3-12F0-83F0-41F6
TEST(JsonReaderParse, AcceptsTheDeepestNesting)
{
    EXPECT_TRUE(
        JsonReader::parse(std::string_view(
            nestedToDepth(api_test::kDeepestAccepted))).has_value());
}

// uses-cert: stamp GOLD 341D-8EF7-4685-0F50
TEST(JsonReaderParse, RefusesDeeperNesting)
{
    EXPECT_EQ(refusalOf(nestedToDepth(api_test::kDeepestAccepted + 1)),
              ApiError::TooLarge);
}

// uses-cert: stamp GOLD 1581-F7E5-BCF2-D9CF
TEST(JsonReaderParse, AcceptsTheMostMembers)
{
    const std::string text = objectWithMembers(api_test::kMostMembers);
    EXPECT_TRUE(JsonReader::parse(std::string_view(text)).has_value());
}

// uses-cert: stamp GOLD 9144-F2A4-4F77-B940
TEST(JsonReaderParse, RefusesOneMemberTooMany)
{
    EXPECT_EQ(refusalOf(objectWithMembers(api_test::kMostMembers + 1)),
              ApiError::TooLarge);
}

// uses-cert: stamp GOLD 9842-9B03-0BAC-FDED
TEST(JsonReaderParse, AcceptsTheLargestBody)
{
    const std::string text = bodyOfSize(api_test::kLargestBody);
    EXPECT_TRUE(JsonReader::parse(std::string_view(text)).has_value());
}

// uses-cert: stamp GOLD AE90-9E21-3DB6-9C26
TEST(JsonReaderParse, RefusesALargerBody)
{
    EXPECT_EQ(refusalOf(bodyOfSize(api_test::kLargestBody + 1)),
              ApiError::TooLarge);
}

}  // namespace

namespace {

/// True when a body of the size is read under the limit; a refusal must be
/// TooLarge.
// uses-cert: stamp GOLD A298-F591-403D-4081
bool readsUnder(std::size_t size, std::size_t limit)
{
    const std::string text = bodyOfSize(size);
    const auto parsed =
        JsonReader::parse(std::string_view(text), boot::byteSize(limit));
    EXPECT_TRUE(parsed.has_value() || parsed.error() == ApiError::TooLarge);
    return parsed.has_value();
}

}  // namespace

// uses-cert: stamp GOLD A62F-2CE9-95D7-E40C
TEST(JsonReaderParse, AcceptsABodyExactlyAtTheGivenLimit)
{
    EXPECT_TRUE(readsUnder(api_test::kSmallBodyLimit,
                           api_test::kSmallBodyLimit));
    EXPECT_TRUE(readsUnder(api_test::kLargeBodyLimit,
                           api_test::kLargeBodyLimit));
}

// uses-cert: stamp GOLD 5534-9B18-5D77-BFA3
TEST(JsonReaderParse, RefusesABodyOneByteOverTheGivenLimit)
{
    EXPECT_FALSE(readsUnder(api_test::kSmallBodyLimit + 1,
                            api_test::kSmallBodyLimit));
    EXPECT_FALSE(readsUnder(api_test::kLargeBodyLimit + 1,
                            api_test::kLargeBodyLimit));
}
