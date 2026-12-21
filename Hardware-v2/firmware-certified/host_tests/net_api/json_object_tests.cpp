// uses-cert: stamp-file GOLD E0EF-351B-5730-755C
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
// uses-cert: stamp GOLD BE95-0EF1-2D9B-9792
api::JsonObject objectOf(std::string_view text)
{
    return JsonReader::parse(text).value();
}

// uses-cert: stamp GOLD 35CF-0312-EF0A-5AF9
TEST(JsonObject, ReadsAText)
{
    EXPECT_EQ(objectOf(R"({"a":"radio"})").text("a"), "radio");
}

// uses-cert: stamp GOLD 3001-930E-0433-05AA
TEST(JsonObject, ReadsANegativeInteger)
{
    EXPECT_EQ(objectOf(R"({"a":-42})").integer("a"),
              api_test::kNegativeWhole);
}

// uses-cert: stamp GOLD 2AD2-3879-38BA-2106
TEST(JsonObject, ReadsANegativeDecimal)
{
    EXPECT_EQ(objectOf(R"({"a":-20.5})").decimal("a"),
              api_test::kNegativeDecimal);
}

// uses-cert: stamp GOLD 74C5-C69F-42EC-AE46
TEST(JsonObject, ReadsAnExponentAsADecimal)
{
    EXPECT_EQ(objectOf(R"({"a":1.5e3})").decimal("a"),
              api_test::kExponentValue);
}

// uses-cert: stamp GOLD 30C3-11F4-9B81-058D
TEST(JsonObject, ReadsBothBooleans)
{
    const auto object = objectOf(R"({"t":true,"f":false})");
    EXPECT_EQ(object.boolean("t"), true);
    EXPECT_EQ(object.boolean("f"), false);
}

// uses-cert: stamp GOLD 079C-EB68-D4DB-6683
TEST(JsonObject, ReadsAnIntegerBeyondThirtyTwoBits)
{
    EXPECT_EQ(objectOf(R"({"a":5000000000})").integer("a"),
              api_test::kBeyondInt32);
}

// uses-cert: stamp GOLD 5E5C-72D7-2201-C805
TEST(JsonObject, ReadsTheLargestInteger)
{
    EXPECT_EQ(objectOf(R"({"a":9223372036854775807})").integer("a"),
              api_test::kLargestWhole);
}

// uses-cert: stamp GOLD 7C62-0144-7C98-13C4
TEST(JsonObject, RefusesAnIntegerBeyondSixtyFourBits)
{
    EXPECT_EQ(objectOf(R"({"a":9223372036854775808})").integer("a").error(),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD 8002-C58A-D25E-B34C
TEST(JsonObject, RefusesAFractionAsAnInteger)
{
    EXPECT_EQ(objectOf(R"({"a":1.5})").integer("a").error(),
              ApiError::WrongType);
}

// uses-cert: stamp GOLD F687-56F6-979E-1D6B
TEST(JsonObject, RefusesAnExponentAsAnInteger)
{
    EXPECT_EQ(objectOf(R"({"a":1e3})").integer("a").error(),
              ApiError::WrongType);
}

// uses-cert: stamp GOLD 7A63-4635-E5EB-9937
TEST(JsonObject, RefusesADecimalBeyondTheDoubles)
{
    EXPECT_EQ(objectOf(R"({"a":1e999})").decimal("a").error(),
              ApiError::OutOfRange);
}

// uses-cert: stamp GOLD 4D48-9542-69DE-E069
TEST(JsonObject, ReportsAMissingField)
{
    const auto object = objectOf("{}");
    EXPECT_EQ(object.text("a").error(), ApiError::MissingField);
    EXPECT_EQ(object.object("a").error(), ApiError::MissingField);
}

// uses-cert: stamp GOLD D8C0-D050-E717-A2E2
TEST(JsonObject, ReportsAWrongType)
{
    const auto object = objectOf(R"({"a":"1"})");
    EXPECT_EQ(object.integer("a").error(), ApiError::WrongType);
    EXPECT_EQ(object.decimal("a").error(), ApiError::WrongType);
    EXPECT_EQ(object.boolean("a").error(), ApiError::WrongType);
    EXPECT_EQ(object.object("a").error(), ApiError::WrongType);
    EXPECT_EQ(object.array("a").error(), ApiError::WrongType);
}

// uses-cert: stamp GOLD 46C8-201D-91D9-5D74
TEST(JsonObject, ReportsNullAsAWrongType)
{
    const auto object = objectOf(R"({"a":null})");
    EXPECT_EQ(object.text("a").error(), ApiError::WrongType);
    EXPECT_EQ(object.integer("a").error(), ApiError::WrongType);
}

// uses-cert: stamp GOLD D531-A439-54EF-1FE4
TEST(JsonObject, AcceptsBothSlashForms)
{
    const auto object = objectOf(R"({"a":"x\/y","b":"x/y"})");
    EXPECT_EQ(object.text("a"), "x/y");
    EXPECT_EQ(object.text("b"), "x/y");
}

// uses-cert: stamp GOLD 0AD4-F78D-5864-AAD8
TEST(JsonObject, DecodesAQuoteAndABackslash)
{
    EXPECT_EQ(objectOf(R"({"a":"\"x\\"})").text("a"), "\"x\\");
}

// uses-cert: stamp GOLD E171-0C6B-C102-FF51
TEST(JsonObject, DecodesTheControlEscapes)
{
    EXPECT_EQ(objectOf(R"({"a":"\n\t\r\b\f"})").text("a"), "\n\t\r\b\f");
}

// uses-cert: stamp GOLD 3451-7706-9E86-1505
TEST(JsonObject, DecodesACodePointToUtf8)
{
    EXPECT_EQ(objectOf(R"({"a":"\u0041\u00e8\u20ac"})").text("a"),
              "A\u00e8\u20ac");
}

// uses-cert: stamp GOLD A849-B6B1-4453-2D2A
TEST(JsonObject, KeepsUtf8AsItIs)
{
    EXPECT_EQ(objectOf("{\"a\":\"Citt\u00e0\"}").text("a"), "Citt\u00e0");
}

// uses-cert: stamp GOLD C95B-8EE3-95B1-ED4E
TEST(JsonObject, DecodesAMemberName)
{
    EXPECT_EQ(objectOf(R"({"a\/b":"x"})").text("a/b"), "x");
}

// uses-cert: stamp GOLD 29E4-FAF7-A85E-79AF
TEST(JsonObject, ReadsANestedObject)
{
    const auto nested = objectOf(R"({"o":{"a":"x"}})").object("o");
    ASSERT_TRUE(nested.has_value());
    EXPECT_EQ(nested->text("a"), "x");
}

// uses-cert: stamp GOLD 6C7B-0A7A-B426-596D
TEST(JsonArray, ReadsItsSizeAndNumbers)
{
    const auto list = objectOf(R"({"l":[7,8,9]})").array("l");
    ASSERT_TRUE(list.has_value());
    EXPECT_EQ(list->size(), api_test::kListSize);
    EXPECT_EQ(list->integer(api_test::kListSize - 1),
              api_test::kLastElement);
}

// uses-cert: stamp GOLD 49F0-AA01-6FDE-AFB8
TEST(JsonArray, ReadsItsObjects)
{
    const auto list = objectOf(R"({"l":[{"a":"x"},{"a":"y"}]})").array("l");
    ASSERT_TRUE(list.has_value());
    EXPECT_EQ(list->object(1).value().text("a"), "y");
}

// uses-cert: stamp GOLD 6576-CADD-748B-474B
TEST(JsonArray, ReportsAnElementPastTheEnd)
{
    const auto list = objectOf(R"({"l":[]})").array("l");
    ASSERT_TRUE(list.has_value());
    EXPECT_EQ(list->integer(0).error(), ApiError::MissingField);
    EXPECT_EQ(list->object(0).error(), ApiError::MissingField);
}

// uses-cert: stamp GOLD D6DC-F277-D687-D17B
TEST(JsonArray, ReportsAnElementOfAnotherType)
{
    const auto list = objectOf(R"({"l":["x"]})").array("l");
    ASSERT_TRUE(list.has_value());
    EXPECT_EQ(list->integer(0).error(), ApiError::WrongType);
    EXPECT_EQ(list->object(0).error(), ApiError::WrongType);
}

}  // namespace
