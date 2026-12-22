// uses-cert: stamp-file GOLD 440C-0174-CDF3-16A8
/// @file
/// Host tests of the names no health section can take.

#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "boot/health_render.hpp"
#include "boot/health_section_constants.hpp"
#include "boot/health_sections.hpp"
#include "boot/json_constants.hpp"
#include "card_member_names.hpp"
#include "fake_health_section.hpp"
#include "health_sections_test_constants.hpp"

namespace {

using boot_test::sectionsBuild;

/// No section can have this name: it is refused as reserved.
// uses-cert: stamp GOLD F70F-1ACC-0612-95B5
void expectRefused(std::string_view name)
{
    const auto checked = boot::SectionName::check(name);
    ASSERT_FALSE(checked.has_value()) << name;
    EXPECT_EQ(checked.error(), boot::SectionNameError::Reserved) << name;
}

/// Every member of the card is one of the reserved names.
// uses-cert: stamp GOLD 71B7-C654-509A-3565
void expectAllReserved(const std::string& card)
{
    const auto names = boot_test::memberNames(card);
    EXPECT_FALSE(names.empty()) << card;
    for (const std::string_view name : names) {
        EXPECT_NE(std::ranges::find(boot::kReservedHealthNames, name),
                  boot::kReservedHealthNames.end())
            << name;
    }
}

}  // namespace

/// No section can take a reserved name. The serial field has a capital
/// letter and is refused earlier, for its characters.
// uses-cert: stamp GOLD 9924-6B15-66C8-0EA7
TEST(HealthSectionNamesTest, RefusesEveryReservedName)
{
    for (const std::string_view name : boot::kReservedHealthNames) {
        if (name != boot::kJsonSerialField) {
            expectRefused(name);
        }
    }
}

/// The Wi-Fi state is a member of the card, so no section can take it.
// uses-cert: stamp GOLD 23C8-95DF-4091-C638
TEST(HealthSectionNamesTest, RefusesTheWifiState)
{
    expectRefused(boot::kJsonWifiStateField);
}

/// Only the members of the outermost object are listed, whatever the text
/// of the values holds.
// uses-cert: stamp GOLD 4064-697C-6430-A145
TEST(HealthSectionNamesTest, ListsOnlyTheOuterMemberNames)
{
    EXPECT_EQ(boot_test::memberNames(boot_test::kNestedCard),
              (std::vector<std::string_view>{"outer", "text"}));
}

/// A member the card writes by itself can never be taken by a section.
// uses-cert: stamp GOLD 0978-65DB-9D5E-DC05
TEST(HealthSectionNamesTest, ReservesEveryMemberOfTheCard)
{
    expectAllReserved(
        boot::renderHealth(boot::HealthReport{}, sectionsBuild()));
}

/// The same holds for the members the app requires.
// uses-cert: stamp GOLD 88DE-FACC-C7A2-75CA
TEST(HealthSectionNamesTest, ReservesEveryMemberOfTheAppCard)
{
    expectAllReserved(boot::renderHealth(
        boot::HealthReport{}, sectionsBuild(), boot::AppIdentity{}));
}
