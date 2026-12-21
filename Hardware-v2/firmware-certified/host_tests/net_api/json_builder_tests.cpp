// uses-cert: stamp-file GOLD C8C4-B731-1E36-B43F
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
// uses-cert: stamp GOLD C866-F169-F119-02FA
std::string decimalText(double value)
{
    JsonBuilder builder;
    builder.addDecimal("v", value);
    return builder.str();
}

// uses-cert: stamp GOLD 3327-A653-280D-8A10
TEST(JsonBuilder, WritesAnEmptyObject)
{
    EXPECT_EQ(JsonBuilder{}.str(), "{}");
}

// uses-cert: stamp GOLD 074C-BCE4-3E15-8C08
TEST(JsonBuilder, WritesMembersInOrder)
{
    JsonBuilder builder;
    builder.addText("a", "x");
    builder.addBool("t", JsonBool{true});
    builder.addBool("f", JsonBool{false});
    EXPECT_EQ(builder.str(), R"({"a":"x","t":true,"f":false})");
}

// uses-cert: stamp GOLD 07BF-E71D-9BF7-1F43
TEST(JsonBuilder, WritesSignedNumbers)
{
    JsonBuilder builder;
    builder.addSigned("n", api_test::kNegativeWhole);
    builder.addSigned("m", api_test::kSmallestWhole);
    EXPECT_EQ(builder.str(), R"({"n":-42,"m":-9223372036854775808})");
}

// uses-cert: stamp GOLD 9592-6194-FB1A-6898
TEST(JsonBuilder, WritesUnsignedNumbers)
{
    JsonBuilder builder;
    builder.addUnsigned("u", api_test::kLargestUnsigned);
    EXPECT_EQ(builder.str(), R"({"u":18446744073709551615})");
}

// uses-cert: stamp GOLD 4716-E8B7-2543-EF6A
TEST(JsonBuilder, WritesAWholeDecimalWithoutFraction)
{
    EXPECT_EQ(decimalText(api_test::kWholeLevel), R"({"v":-20})");
    EXPECT_EQ(decimalText(api_test::kHundred), R"({"v":100})");
}

// uses-cert: stamp GOLD A75E-3A82-61BF-E071
TEST(JsonBuilder, WritesADecimalWithoutTrailingZeros)
{
    EXPECT_EQ(decimalText(api_test::kNegativeDecimal), R"({"v":-20.5})");
    EXPECT_EQ(decimalText(api_test::kQuarter), R"({"v":0.25})");
}

// uses-cert: stamp GOLD C936-EABD-07C2-0434
TEST(JsonBuilder, RoundsToTwoDecimals)
{
    EXPECT_EQ(decimalText(api_test::kThreeDecimals), R"({"v":1.24})");
}

// uses-cert: stamp GOLD CA0F-7A68-710C-8D25
TEST(JsonBuilder, NeverWritesNegativeZero)
{
    EXPECT_EQ(decimalText(api_test::kNegativeZero), R"({"v":0})");
    EXPECT_EQ(decimalText(api_test::kTinyNegative), R"({"v":0})");
}

// uses-cert: stamp GOLD F4F9-C9DC-4233-F0FB
TEST(JsonBuilder, NeverWritesAnExponent)
{
    EXPECT_EQ(decimalText(api_test::kHugeWhole),
              R"({"v":1000000000000000000000})");
}

// uses-cert: stamp GOLD 3869-5759-F678-E453
TEST(JsonBuilder, WritesNullForANumberJsonCannotHold)
{
    using Limits = std::numeric_limits<double>;
    EXPECT_EQ(decimalText(Limits::infinity()), R"({"v":null})");
    EXPECT_EQ(decimalText(Limits::quiet_NaN()), R"({"v":null})");
}

// uses-cert: stamp GOLD AECA-73CA-9928-7C19
TEST(JsonBuilder, EscapesTextsAndNames)
{
    JsonBuilder builder;
    builder.addText("a\"b", "\"\\/\n\t\r\b\f\x01\x1f");
    EXPECT_EQ(builder.str(),
              R"({"a\"b":"\"\\/\n\t\r\b\f\u0001\u001f"})");
}

// uses-cert: stamp GOLD EBDD-36FA-D76D-EDC6
TEST(JsonBuilder, WritesATextTheReaderDecodesBack)
{
    JsonBuilder builder;
    builder.addText("a", "Citt\u00e0 \"1\"\n\x02");
    const std::string body = builder.str();
    const auto read = api::JsonReader::parse(std::string_view(body));
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->text("a"), "Citt\u00e0 \"1\"\n\x02");
}

// uses-cert: stamp GOLD 7087-ADE0-61AA-5342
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

// uses-cert: stamp GOLD 89FD-A35F-FBF4-1CB5
TEST(JsonArrayBuilder, WritesAnEmptyList)
{
    EXPECT_EQ(JsonArrayBuilder{}.str(), "[]");
}

// uses-cert: stamp GOLD 8E8A-2318-831C-6525
TEST(JsonArrayBuilder, WritesElementsInOrder)
{
    JsonBuilder object;
    object.addText("a", "x");
    JsonArrayBuilder list;
    list.addObject(object);
    list.addSigned(-1);
    EXPECT_EQ(list.str(), R"([{"a":"x"},-1])");
}

// uses-cert: stamp GOLD 200A-78DB-22EE-CF6B
TEST(JsonBuilder, WritesAFineDecimalWithAtMostThreeDecimals)
{
    api::JsonBuilder body;
    body.addFineDecimal("a", api_test::kFineQ);
    body.addFineDecimal("b", api_test::kThreeDecimals);
    body.addFineDecimal("c", api_test::kQuarter);
    EXPECT_EQ(body.str(), R"({"a":1.414,"b":1.239,"c":0.25})");
}

}  // namespace
