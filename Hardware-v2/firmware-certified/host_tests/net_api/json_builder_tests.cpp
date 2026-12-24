// uses-cert: stamp-file GOLD A68D-D4A6-3AF7-C640
/// @file
/// The exact text the JSON builders write.

#include <gtest/gtest.h>

#include <limits>
#include <string>

#include "api/json_builder.hpp"
#include "api/json_reader.hpp"
#include "api_test_constants.hpp"

namespace {

using api::JsonArrayBuilder;
using api::JsonBool;
using api::JsonBuilder;

/// The text of an object holding one decimal.
// uses-cert: stamp GOLD 1DA0-D0A9-43D2-0946
std::string decimalText(double value)
{
    JsonBuilder builder;
    builder.addDecimal("v", value);
    return builder.str();
}

// uses-cert: stamp GOLD 4A7B-5FFA-1AC8-27F6
TEST(JsonBuilder, WritesAnEmptyObject)
{
    EXPECT_EQ(JsonBuilder{}.str(), "{}");
}

// uses-cert: stamp GOLD 4EB8-BFF1-98DE-4CDA
TEST(JsonBuilder, WritesMembersInOrder)
{
    JsonBuilder builder;
    builder.addText("a", "x");
    builder.addBool("t", JsonBool{true});
    builder.addBool("f", JsonBool{false});
    EXPECT_EQ(builder.str(), R"({"a":"x","t":true,"f":false})");
}

// uses-cert: stamp GOLD 5D8D-E994-9F11-9262
TEST(JsonBuilder, WritesSignedNumbers)
{
    JsonBuilder builder;
    builder.addSigned("n", api_test::kNegativeWhole);
    builder.addSigned("m", api_test::kSmallestWhole);
    EXPECT_EQ(builder.str(), R"({"n":-42,"m":-9223372036854775808})");
}

// uses-cert: stamp GOLD BF31-9413-BA33-29C1
TEST(JsonBuilder, WritesUnsignedNumbers)
{
    JsonBuilder builder;
    builder.addUnsigned("u", api_test::kLargestUnsigned);
    EXPECT_EQ(builder.str(), R"({"u":18446744073709551615})");
}

// uses-cert: stamp GOLD 82B9-C893-C0CF-E64F
TEST(JsonBuilder, WritesAWholeDecimalWithoutFraction)
{
    EXPECT_EQ(decimalText(api_test::kWholeLevel), R"({"v":-20})");
    EXPECT_EQ(decimalText(api_test::kHundred), R"({"v":100})");
}

// uses-cert: stamp GOLD 71C1-244F-AADD-A055
TEST(JsonBuilder, WritesADecimalWithoutTrailingZeros)
{
    EXPECT_EQ(decimalText(api_test::kNegativeDecimal), R"({"v":-20.5})");
    EXPECT_EQ(decimalText(api_test::kQuarter), R"({"v":0.25})");
}

// uses-cert: stamp GOLD 3E75-2F2B-6817-D604
TEST(JsonBuilder, RoundsToTwoDecimals)
{
    EXPECT_EQ(decimalText(api_test::kThreeDecimals), R"({"v":1.24})");
}

// uses-cert: stamp GOLD ED27-693C-A9DD-0DAB
TEST(JsonBuilder, NeverWritesNegativeZero)
{
    EXPECT_EQ(decimalText(api_test::kNegativeZero), R"({"v":0})");
    EXPECT_EQ(decimalText(api_test::kTinyNegative), R"({"v":0})");
}

// uses-cert: stamp GOLD 6864-2E5E-E346-35AA
TEST(JsonBuilder, NeverWritesAnExponent)
{
    EXPECT_EQ(decimalText(api_test::kHugeWhole),
              R"({"v":1000000000000000000000})");
}

// uses-cert: stamp GOLD FADA-FA0E-D9EC-BC18
TEST(JsonBuilder, WritesNullForANumberJsonCannotHold)
{
    using Limits = std::numeric_limits<double>;
    EXPECT_EQ(decimalText(Limits::infinity()), R"({"v":null})");
    EXPECT_EQ(decimalText(Limits::quiet_NaN()), R"({"v":null})");
}

// uses-cert: stamp GOLD 9C43-9C00-2148-C8F3
TEST(JsonBuilder, EscapesTextsAndNames)
{
    JsonBuilder builder;
    builder.addText("a\"b", "\"\\/\n\t\r\b\f\x01\x1f");
    EXPECT_EQ(builder.str(),
              R"({"a\"b":"\"\\/\n\t\r\b\f\u0001\u001f"})");
}

// uses-cert: stamp GOLD 6CD1-9AFA-F50F-7F11
TEST(JsonBuilder, WritesATextTheReaderDecodesBack)
{
    JsonBuilder builder;
    builder.addText("a", "Citt\u00e0 \"1\"\n\x02");
    const std::string body = builder.str();
    const auto read = api::JsonReader::parse(std::string_view(body));
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->text("a"), "Citt\u00e0 \"1\"\n\x02");
}

// uses-cert: stamp GOLD 3006-F529-83F7-29A0
TEST(JsonBuilder, NestsObjectsAndLists)
{
    JsonBuilder inner;
    inner.addSigned("n", 1);
    JsonArrayBuilder list;
    list.addSigned(2);
    JsonBuilder builder;
    builder.addObject("o", inner);
    builder.addArray("l", list);
    EXPECT_EQ(builder.str(), R"({"o":{"n":1},"l":[2]})");
}

// uses-cert: stamp GOLD BC9B-75A4-09ED-B98F
TEST(JsonArrayBuilder, WritesAnEmptyList)
{
    EXPECT_EQ(JsonArrayBuilder{}.str(), "[]");
}

// uses-cert: stamp GOLD 35F2-DF31-83A2-082D
TEST(JsonArrayBuilder, WritesElementsInOrder)
{
    JsonBuilder object;
    object.addText("a", "x");
    JsonArrayBuilder list;
    list.addObject(object);
    list.addSigned(-1);
    EXPECT_EQ(list.str(), R"([{"a":"x"},-1])");
}

// uses-cert: stamp GOLD C081-AD1C-1A7B-8907
TEST(JsonBuilder, WritesAFineDecimalWithAtMostThreeDecimals)
{
    api::JsonBuilder body;
    body.addFineDecimal("a", api_test::kFineQ);
    body.addFineDecimal("b", api_test::kThreeDecimals);
    body.addFineDecimal("c", api_test::kQuarter);
    EXPECT_EQ(body.str(), R"({"a":1.414,"b":1.239,"c":0.25})");
}

}  // namespace
