// uses-cert: stamp-file GOLD 0D60-8D58-F305-5B50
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
// uses-cert: stamp GOLD E1DF-5317-7E03-1711
void expectRefused(std::string_view name)
{
    const auto checked = boot::SectionName::check(name);
    ASSERT_FALSE(checked.has_value()) << name;
    EXPECT_EQ(checked.error(), boot::SectionNameError::Reserved) << name;
}

/// Every member of the card is one of the reserved names.
// uses-cert: stamp GOLD A5FF-5125-1B5B-6662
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
// uses-cert: stamp GOLD 14AB-304F-1B9A-1C1A
TEST(HealthSectionNamesTest, RefusesEveryReservedName)
{
    for (const std::string_view name : boot::kReservedHealthNames) {
        if (name != boot::kJsonSerialField) {
            expectRefused(name);
        }
    }
}

/// The Wi-Fi state is a member of the card, so no section can take it.
// uses-cert: stamp GOLD F9AA-F8B8-D075-6B9B
TEST(HealthSectionNamesTest, RefusesTheWifiState)
{
    expectRefused(boot::kJsonWifiStateField);
}

/// Only the members of the outermost object are listed, whatever the text
/// of the values holds.
// uses-cert: stamp GOLD 1CA6-550C-54B1-6C44
TEST(HealthSectionNamesTest, ListsOnlyTheOuterMemberNames)
{
    EXPECT_EQ(boot_test::memberNames(boot_test::kNestedCard),
              (std::vector<std::string_view>{"outer", "text"}));
}

/// A member the card writes by itself can never be taken by a section.
// uses-cert: stamp GOLD CB0E-99DA-BB17-CF55
TEST(HealthSectionNamesTest, ReservesEveryMemberOfTheCard)
{
    expectAllReserved(
        boot::renderHealth(boot::HealthReport{}, sectionsBuild()));
}

/// The same holds for the members the app requires.
// uses-cert: stamp GOLD 891C-569B-E07B-ABD4
TEST(HealthSectionNamesTest, ReservesEveryMemberOfTheAppCard)
{
    expectAllReserved(boot::renderHealth(
        boot::HealthReport{}, sectionsBuild(), boot::AppIdentity{}));
}
