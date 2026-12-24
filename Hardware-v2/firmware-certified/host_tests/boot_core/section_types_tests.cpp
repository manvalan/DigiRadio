// uses-cert: stamp-file GOLD 0E31-40F0-75EE-1CE9
/// @file
/// Host tests of the checked name and value of a health section.

#include <string>

#include <gtest/gtest.h>

#include "boot/health_section_constants.hpp"
#include "boot/json_constants.hpp"
#include "boot/section_name.hpp"
#include "boot/section_value.hpp"
#include "health_sections_test_constants.hpp"

namespace {

using boot::SectionName;
using boot::SectionNameError;
using boot::SectionValue;
using boot::SectionValueError;

static_assert(SectionName::fixed("tuner").text() == "tuner");
static_assert(!SectionName::check(boot::kJsonStatusField).has_value());
static_assert(!SectionName::check("a-b").has_value());

}  // namespace

// uses-cert: stamp GOLD 9C78-33F0-D253-81D9
TEST(SectionNameTest, RefusesAnEmptyText)
{
    EXPECT_EQ(SectionName::check("").error(), SectionNameError::Empty);
}

// uses-cert: stamp GOLD A1BB-D297-34F7-79C0
TEST(SectionNameTest, TakesTheLongestNameAndRefusesOneMoreByte)
{
    const std::string longest(boot::kMaxHealthSectionNameBytes, 'n');
    const std::string over = longest + "n";
    ASSERT_TRUE(SectionName::check(longest).has_value());
    EXPECT_EQ(SectionName::check(longest)->text(), longest);
    EXPECT_EQ(SectionName::check(over).error(), SectionNameError::TooLong);
}

// uses-cert: stamp GOLD 66BC-BD76-5D29-29CF
TEST(SectionNameTest, RefusesEveryReservedName)
{
    for (const std::string_view name : boot::kReservedHealthNames) {
        if (name == boot::kJsonSerialField) {
            continue;
        }
        const auto checked = SectionName::check(name);
        ASSERT_FALSE(checked.has_value()) << name;
        EXPECT_EQ(checked.error(), SectionNameError::Reserved) << name;
    }
}

/// Lower case letters, digits and the underscore make a name.
// uses-cert: stamp GOLD 7041-7FA1-F3D1-5D56
TEST(SectionNameTest, TakesLowerCaseDigitsAndUnderscore)
{
    for (const char *name : boot_test::kGoodNames) {
        EXPECT_TRUE(SectionName::check(name).has_value()) << name;
    }
}

/// Any other byte is refused.
// uses-cert: stamp GOLD D74C-6F53-99EA-05C2
TEST(SectionNameTest, RefusesEveryOtherCharacter)
{
    for (const char *name : boot_test::kBadNames) {
        const auto checked = SectionName::check(name);
        ASSERT_FALSE(checked.has_value()) << name;
        EXPECT_EQ(checked.error(), SectionNameError::BadCharacter) << name;
    }
}

/// The characters are checked before the reserved names, so the one
/// reserved name with a capital letter is refused for its letter.
// uses-cert: stamp GOLD 5D54-2918-2987-23D4
TEST(SectionNameTest, ChecksTheCharactersBeforeTheReservedNames)
{
    EXPECT_EQ(SectionName::check(boot::kJsonSerialField).error(),
              SectionNameError::BadCharacter);
}

// uses-cert: stamp GOLD CDE3-7B7B-43E0-9969
TEST(SectionValueTest, KeepsTheTextAndItsSize)
{
    const std::string text = boot_test::kObjectValue;
    const auto value = SectionValue::make(text);
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(value->text(), text);
    EXPECT_EQ(value->size().value(), text.size());
}

// uses-cert: stamp GOLD C7A6-479F-7CC8-9BC9
TEST(SectionValueTest, RefusesAnEmptyText)
{
    EXPECT_EQ(SectionValue::make("").error(), SectionValueError::Empty);
    EXPECT_FALSE(boot::sectionValueOrNone("").has_value());
}

/// Every kind of JSON value is taken as it is written.
// uses-cert: stamp GOLD D472-DFD3-D37A-EFDA
TEST(SectionValueTest, TakesEveryKindOfJsonValue)
{
    for (const char *text : boot_test::kGoodValues) {
        const auto value = SectionValue::make(text);
        ASSERT_TRUE(value.has_value()) << text;
        EXPECT_EQ(value->text(), text);
    }
}

/// A text that is not one JSON value, or nests too deep, is refused.
// uses-cert: stamp GOLD BB3A-EECD-F4C9-B564
TEST(SectionValueTest, RefusesATextThatIsNotJson)
{
    for (const char *text : boot_test::kNotJsonValues) {
        const auto value = SectionValue::make(text);
        ASSERT_FALSE(value.has_value()) << text;
        EXPECT_EQ(value.error(), SectionValueError::NotJson) << text;
        EXPECT_FALSE(boot::sectionValueOrNone(text).has_value()) << text;
    }
}

// uses-cert: stamp GOLD E225-0F44-025D-CC90
TEST(SectionValueTest, TakesTheLongestValueAndRefusesOneMoreByte)
{
    const std::string longest(boot::kMaxHealthSectionBytes, '1');
    EXPECT_TRUE(boot::sectionValueOrNone(longest).has_value());
    EXPECT_EQ(SectionValue::make(longest + "1").error(),
              SectionValueError::TooLarge);
}
