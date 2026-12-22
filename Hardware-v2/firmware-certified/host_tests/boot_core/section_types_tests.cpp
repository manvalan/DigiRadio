// uses-cert: stamp-file GOLD 83B6-B3C0-AA05-2BF2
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

}  // namespace

// uses-cert: stamp GOLD 63D1-4FE7-9522-3B39
TEST(SectionNameTest, RefusesAnEmptyText)
{
    EXPECT_EQ(SectionName::check("").error(), SectionNameError::Empty);
}

// uses-cert: stamp GOLD 9B1B-E1B4-2845-4068
TEST(SectionNameTest, TakesTheLongestNameAndRefusesOneMoreByte)
{
    const std::string longest(boot::kMaxHealthSectionNameBytes, 'n');
    const std::string over = longest + "n";
    ASSERT_TRUE(SectionName::check(longest).has_value());
    EXPECT_EQ(SectionName::check(longest)->text(), longest);
    EXPECT_EQ(SectionName::check(over).error(), SectionNameError::TooLong);
}

// uses-cert: stamp GOLD DEA1-3C61-9D4E-68E0
TEST(SectionNameTest, RefusesEveryReservedName)
{
    for (const auto name : boot::kReservedHealthNames) {
        const auto checked = SectionName::check(name);
        ASSERT_FALSE(checked.has_value()) << name;
        EXPECT_EQ(checked.error(), SectionNameError::Reserved) << name;
    }
}

// uses-cert: stamp GOLD BA41-CB12-37EE-8C46
TEST(SectionValueTest, KeepsTheTextAndItsSize)
{
    const std::string text = boot_test::kObjectValue;
    const auto value = SectionValue::make(text);
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(value->text(), text);
    EXPECT_EQ(value->size().value(), text.size());
}

// uses-cert: stamp GOLD 5AC1-E348-DC6B-98EB
TEST(SectionValueTest, RefusesAnEmptyText)
{
    EXPECT_EQ(SectionValue::make("").error(), SectionValueError::Empty);
    EXPECT_FALSE(boot::sectionValueOrNone("").has_value());
}

// uses-cert: stamp GOLD C4E3-8BE8-24CC-A719
TEST(SectionValueTest, TakesTheLongestValueAndRefusesOneMoreByte)
{
    const std::string longest(boot::kMaxHealthSectionBytes, '1');
    EXPECT_TRUE(boot::sectionValueOrNone(longest).has_value());
    EXPECT_EQ(SectionValue::make(longest + "1").error(),
              SectionValueError::TooLarge);
}
