// uses-cert: stamp-file GOLD F890-CE26-45D6-3EA2
/// @file
/// Reading the members of a parsed body.

#include <gtest/gtest.h>

#include <string_view>

#include "api/json_reader.hpp"
#include "api_test_constants.hpp"

namespace {

using api::ApiError;
using api::JsonReader;

/// The object of a body that must be valid and outlive the result.
// uses-cert: stamp GOLD C843-8773-D4CA-AA56
api::JsonObject objectOf(std::string_view text)
{
    return JsonReader::parse(text).value();
}

// uses-cert: stamp GOLD 96D3-CA66-D901-00AF
TEST(JsonObject, ReadsAText)
{
    EXPECT_EQ(objectOf(R"({"a":"radio"})").text("a"), "radio");
}

// uses-cert: stamp GOLD 458A-7F57-14D3-EBDB
TEST(JsonObject, ReadsANegativeInteger)
{
    EXPECT_EQ(objectOf(R"({"a":-42})").integer("a"),
              api_test::kNegativeWhole);
}

// uses-cert: stamp GOLD 72F9-44F0-351F-F610
TEST(JsonObject, ReadsANegativeDecimal)
{
    EXPECT_EQ(objectOf(R"({"a":-20.5})").decimal("a"),
              api_test::kNegativeDecimal);
}

// uses-cert: stamp GOLD 244C-00CA-B1CF-0BBF
TEST(JsonObject, ReadsAnExponentAsADecimal)
{
    EXPECT_EQ(objectOf(R"({"a":1.5e3})").decimal("a"),
              api_test::kExponentValue);
}

// uses-cert: stamp GOLD BE71-8C29-E51E-68B2
TEST(JsonObject, ReadsBothBooleans)
{
    const auto object = objectOf(R"({"t":true,"f":false})");
    EXPECT_EQ(object.boolean("t"), true);
    EXPECT_EQ(object.boolean("f"), false);
}

// uses-cert: stamp GOLD DB8E-403A-7D5A-6381
TEST(JsonObject, ReadsAnIntegerBeyondThirtyTwoBits)
{
    EXPECT_EQ(objectOf(R"({"a":5000000000})").integer("a"),
              api_test::kBeyondInt32);
}

// uses-cert: stamp GOLD 0FE6-B39D-EB47-3737
TEST(JsonObject, ReadsTheLargestInteger)
{
    EXPECT_EQ(objectOf(R"({"a":9223372036854775807})").integer("a"),
              api_test::kLargestWhole);
}

// uses-cert: stamp GOLD B109-048C-C51E-50B6
TEST(JsonObject, RefusesAnIntegerBeyondSixtyFourBits)
{
    EXPECT_EQ(objectOf(R"({"a":9223372036854775808})").integer("a").error(),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD 7BF7-B281-D498-3821
TEST(JsonObject, RefusesAFractionAsAnInteger)
{
    EXPECT_EQ(objectOf(R"({"a":1.5})").integer("a").error(),
              ApiError::WrongType);
}

// uses-cert: stamp GOLD 3431-012E-8F00-1A7D
TEST(JsonObject, RefusesAnExponentAsAnInteger)
{
    EXPECT_EQ(objectOf(R"({"a":1e3})").integer("a").error(),
              ApiError::WrongType);
}

// uses-cert: stamp GOLD 077B-C0A0-9C3B-F7CA
TEST(JsonObject, RefusesADecimalBeyondTheDoubles)
{
    EXPECT_EQ(objectOf(R"({"a":1e999})").decimal("a").error(),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD DBEE-CDF6-352B-01F1
TEST(JsonObject, ReportsAMissingField)
{
    const auto object = objectOf("{}");
    EXPECT_EQ(object.text("a").error(), ApiError::MissingField);
    EXPECT_EQ(object.object("a").error(), ApiError::MissingField);
}

// uses-cert: stamp GOLD 8688-F172-B60D-22BA
TEST(JsonObject, ReportsAWrongType)
{
    const auto object = objectOf(R"({"a":"1"})");
    EXPECT_EQ(object.integer("a").error(), ApiError::WrongType);
    EXPECT_EQ(object.decimal("a").error(), ApiError::WrongType);
    EXPECT_EQ(object.boolean("a").error(), ApiError::WrongType);
    EXPECT_EQ(object.object("a").error(), ApiError::WrongType);
    EXPECT_EQ(object.array("a").error(), ApiError::WrongType);
}

// uses-cert: stamp GOLD 9726-34E9-C64D-7945
TEST(JsonObject, ReportsNullAsAWrongType)
{
    const auto object = objectOf(R"({"a":null})");
    EXPECT_EQ(object.text("a").error(), ApiError::WrongType);
    EXPECT_EQ(object.integer("a").error(), ApiError::WrongType);
}

// uses-cert: stamp GOLD E3A7-1E2D-6F90-C101
TEST(JsonObject, AcceptsBothSlashForms)
{
    const auto object = objectOf(R"({"a":"x\/y","b":"x/y"})");
    EXPECT_EQ(object.text("a"), "x/y");
    EXPECT_EQ(object.text("b"), "x/y");
}

// uses-cert: stamp GOLD E6F8-D813-1215-9509
TEST(JsonObject, DecodesAQuoteAndABackslash)
{
    EXPECT_EQ(objectOf(R"({"a":"\"x\\"})").text("a"), "\"x\\");
}

// uses-cert: stamp GOLD E332-9B8C-0CD1-10F6
TEST(JsonObject, DecodesTheControlEscapes)
{
    EXPECT_EQ(objectOf(R"({"a":"\n\t\r\b\f"})").text("a"), "\n\t\r\b\f");
}

// uses-cert: stamp GOLD A0F2-277D-4FA8-7FBD
TEST(JsonObject, DecodesACodePointToUtf8)
{
    EXPECT_EQ(objectOf(R"({"a":"\u0041\u00e8\u20ac"})").text("a"),
              "A\u00e8\u20ac");
}

// uses-cert: stamp GOLD 22EB-DD4C-1585-6963
TEST(JsonObject, KeepsUtf8AsItIs)
{
    EXPECT_EQ(objectOf("{\"a\":\"Citt\u00e0\"}").text("a"), "Citt\u00e0");
}

// uses-cert: stamp GOLD 0C57-331F-2E7C-76AD
TEST(JsonObject, DecodesAMemberName)
{
    EXPECT_EQ(objectOf(R"({"a\/b":"x"})").text("a/b"), "x");
}

// uses-cert: stamp GOLD 00A1-B2DC-F763-F778
TEST(JsonObject, ReadsANestedObject)
{
    const auto nested = objectOf(R"({"o":{"a":"x"}})").object("o");
    ASSERT_TRUE(nested.has_value());
    EXPECT_EQ(nested->text("a"), "x");
}

// uses-cert: stamp GOLD AA2B-CD61-F01A-C155
TEST(JsonArray, ReadsItsSizeAndNumbers)
{
    const auto list = objectOf(R"({"l":[7,8,9]})").array("l");
    ASSERT_TRUE(list.has_value());
    EXPECT_EQ(list->size(), api_test::kListSize);
    EXPECT_EQ(list->integer(api_test::kListSize - 1),
              api_test::kLastElement);
}

// uses-cert: stamp GOLD 1EEE-D3C0-2171-E961
TEST(JsonArray, ReadsItsObjects)
{
    const auto list = objectOf(R"({"l":[{"a":"x"},{"a":"y"}]})").array("l");
    ASSERT_TRUE(list.has_value());
    EXPECT_EQ(list->object(1).value().text("a"), "y");
}

// uses-cert: stamp GOLD 8C6B-1C2E-C956-7F9A
TEST(JsonArray, ReportsAnElementPastTheEnd)
{
    const auto list = objectOf(R"({"l":[]})").array("l");
    ASSERT_TRUE(list.has_value());
    EXPECT_EQ(list->integer(0).error(), ApiError::MissingField);
    EXPECT_EQ(list->object(0).error(), ApiError::MissingField);
}

// uses-cert: stamp GOLD C9F2-D65E-6AF4-730C
TEST(JsonArray, ReportsAnElementOfAnotherType)
{
    const auto list = objectOf(R"({"l":["x"]})").array("l");
    ASSERT_TRUE(list.has_value());
    EXPECT_EQ(list->integer(0).error(), ApiError::WrongType);
    EXPECT_EQ(list->object(0).error(), ApiError::WrongType);
}

}  // namespace
