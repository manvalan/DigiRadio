// uses-cert: stamp-file GOLD ED42-4970-7809-E6F4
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

using boot_test::FakeSection;
using boot_test::refusal;
using boot_test::sectionsBuild;

/// A section with this name is refused as reserved.
// uses-cert: stamp GOLD A9A9-94FF-4E04-8856
void expectRefused(std::string_view name)
{
    const FakeSection section{std::string(name), std::nullopt};
    const std::array<const boot::IHealthSection*, 1> list{&section};
    EXPECT_EQ(refusal(list), boot::HealthSectionError::ReservedName) << name;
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

/// No section can take a reserved name.
// uses-cert: stamp GOLD 12F7-BB92-59F6-16C6
TEST(HealthSectionNamesTest, RefusesEveryReservedName)
{
    for (const std::string_view name : boot::kReservedHealthNames) {
        expectRefused(name);
    }
}

/// The name of the section still to come and of the Wi-Fi state. "radio"
/// is free: the radio chapter registers it as a section.
// uses-cert: stamp GOLD F2E0-9DBD-B0E2-CD63
TEST(HealthSectionNamesTest, RefusesBtAndWifiState)
{
    expectRefused(boot::kJsonBtField);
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
