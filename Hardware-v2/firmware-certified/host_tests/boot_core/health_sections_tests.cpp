// uses-cert: stamp-file GOLD 6A68-FC57-2802-AF65
/// @file
/// Host tests of the sections the chapters add to the health card.

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "api/json_reader.hpp"
#include "boot/health_endpoint.hpp"
#include "boot/health_render.hpp"
#include "boot/health_section.hpp"
#include "boot/health_section_constants.hpp"
#include "boot/health_sections.hpp"
#include "boot/json_constants.hpp"
#include "card_member_names.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "health_sections_test_constants.hpp"

namespace {

/// A section that answers the name and the value the test chose.
// uses-cert: stamp GOLD 61CE-9AEE-597D-D65A
class FakeSection final : public boot::IHealthSection {
public:
    /// Section with a name and a value; nullopt is a failed rendering.
    // uses-cert: stamp GOLD 2A5C-D0B0-0F14-425F
    FakeSection(std::string name, std::optional<std::string> value)
        : name_(std::move(name)), value_(std::move(value))
    {
    }

    /// The chosen name.
    // uses-cert: stamp GOLD 718F-5F2E-F900-E044
    [[nodiscard]] std::string_view name() const override { return name_; }

    /// The chosen value.
    // uses-cert: stamp GOLD 3535-1234-5754-D890
    [[nodiscard]] std::optional<std::string> renderValue() const override
    {
        return value_;
    }

private:
    std::string name_;
    std::optional<std::string> value_;
};

/// A source that answers an identity that was never read.
// uses-cert: stamp GOLD B6D1-00B8-EF83-4B30
class UnreadIdentitySource final : public boot::IAppIdentitySource {
public:
    /// The empty identity.
    // uses-cert: stamp GOLD 1989-FFC0-0D75-B295
    [[nodiscard]] boot::AppIdentity identity() const override { return {}; }
};

/// The sample build.
// uses-cert: stamp GOLD 4045-78E9-2768-8F3E
boot::BuildInfo sampleBuild()
{
    return boot::BuildInfo{boot_test::kSectionsFirmware};
}

/// The card with the given sections, which must be accepted.
// uses-cert: stamp GOLD 58EE-E227-EA5E-884D
std::string cardWith(std::span<const boot::IHealthSection* const> list)
{
    const auto sections = boot::HealthSections::create(list);
    EXPECT_TRUE(sections.has_value());
    return boot::renderHealth(boot::HealthReport{}, sampleBuild(),
                              sections.value_or(boot::HealthSections{}));
}

/// The card with no section, without its closing brace.
// uses-cert: stamp GOLD FABA-3C07-6F09-3325
std::string openCard()
{
    std::string card =
        boot::renderHealth(boot::HealthReport{}, sampleBuild());
    card.pop_back();
    return card;
}

/// The text of one member appended after another.
// uses-cert: stamp GOLD 7BAD-66C4-EE3B-E27D
std::string appended(std::string_view name, std::string_view value)
{
    return std::string(",\"") + std::string(name) + "\":" +
           std::string(value);
}

/// The error of a registration that must be refused.
// uses-cert: stamp GOLD 4E78-DEE6-8073-4FC1
std::optional<boot::HealthSectionError> refusal(
    std::span<const boot::IHealthSection* const> list)
{
    const auto sections = boot::HealthSections::create(list);
    if (sections.has_value()) {
        return std::nullopt;
    }
    return sections.error();
}

/// The card with one section of the given value is the plain card followed
/// by the expected member, and is valid JSON.
// uses-cert: stamp GOLD A12D-FE1A-29C7-9177
void expectMember(const std::optional<std::string>& value,
                  std::string_view expected)
{
    const FakeSection section{boot_test::kFirstSection, value};
    const std::array<const boot::IHealthSection*, 1> list{&section};
    const std::string card = cardWith(list);
    EXPECT_EQ(card,
              openCard() + appended(boot_test::kFirstSection, expected) + "}");
    EXPECT_TRUE(api::JsonReader::parse(card).has_value()) << card;
}

/// Sections with different names, as many as asked.
// uses-cert: stamp GOLD 9FFA-2EB7-F550-1281
std::vector<FakeSection> numberedSections(std::size_t count)
{
    std::vector<FakeSection> sections;
    for (std::size_t index = 0; index < count; ++index) {
        sections.emplace_back("s" + std::to_string(index), std::nullopt);
    }
    return sections;
}

/// The pointers to the sections, as the composition gives them.
// uses-cert: stamp GOLD 1AF7-3B8B-B110-04E3
std::vector<const boot::IHealthSection*> pointersTo(
    const std::vector<FakeSection>& sections)
{
    std::vector<const boot::IHealthSection*> list;
    for (const FakeSection& section : sections) {
        list.push_back(&section);
    }
    return list;
}

/// A section with this name is refused as reserved.
// uses-cert: stamp GOLD 30DB-60EE-179E-211A
void expectRefused(std::string_view name)
{
    const FakeSection section{std::string(name), std::nullopt};
    const std::array<const boot::IHealthSection*, 1> list{&section};
    EXPECT_EQ(refusal(list), boot::HealthSectionError::ReservedName) << name;
}

/// Every member of the card is one of the reserved names.
// uses-cert: stamp GOLD 5F10-B5EB-98FB-2027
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

/// With no section the card is byte for byte the one of before.
// uses-cert: stamp GOLD A550-59D2-9C4E-04B2
TEST(HealthSectionsTest, NoSectionLeavesTheCardUnchanged)
{
    EXPECT_EQ(cardWith({}), openCard() + "}");
}

/// With the identity too, no section changes nothing.
// uses-cert: stamp GOLD 1BFE-FC2B-66F7-B8E4
TEST(HealthSectionsTest, NoSectionLeavesTheAppCardUnchanged)
{
    const boot::AppIdentity identity{};
    EXPECT_EQ(boot::renderHealth(boot::HealthReport{}, sampleBuild(),
                                 identity, boot::HealthSections{}),
              boot::renderHealth(boot::HealthReport{}, sampleBuild(),
                                 identity));
}

/// Sections come after every member, in the order of registration.
// uses-cert: stamp GOLD DCE5-579C-2E70-34F4
TEST(HealthSectionsTest, SectionsFollowTheCardInOrder)
{
    const FakeSection first{boot_test::kFirstSection,
                            boot_test::kObjectValue};
    const FakeSection second{boot_test::kSecondSection,
                             boot_test::kArrayValue};
    const std::array<const boot::IHealthSection*, 2> list{&first, &second};

    const std::string card = cardWith(list);

    EXPECT_EQ(card, openCard() +
                        appended(boot_test::kFirstSection,
                                 boot_test::kObjectValue) +
                        appended(boot_test::kSecondSection,
                                 boot_test::kArrayValue) +
                        "}");
    EXPECT_TRUE(api::JsonReader::parse(card).has_value()) << card;
}

/// Every kind of JSON value is written as the section gives it.
// uses-cert: stamp GOLD 1BBC-7FC6-83E1-6447
TEST(HealthSectionsTest, WritesEveryKindOfValue)
{
    expectMember(boot_test::kObjectValue, boot_test::kObjectValue);
    expectMember(boot_test::kArrayValue, boot_test::kArrayValue);
    expectMember(boot_test::kStringValue, boot_test::kStringValue);
    expectMember(boot_test::kLiteralValue, boot_test::kLiteralValue);
}

/// A failed or empty value is null and the card stays valid.
// uses-cert: stamp GOLD BD95-F29D-E64D-793B
TEST(HealthSectionsTest, FailedOrEmptyValueIsNull)
{
    expectMember(std::nullopt, boot::kJsonNull);
    expectMember(std::string{}, boot::kJsonNull);
}

/// The longest allowed value is written; one byte more is null.
// uses-cert: stamp GOLD 1F1E-F59E-E4BD-B6F3
TEST(HealthSectionsTest, OversizeValueIsNull)
{
    const std::string longest =
        "\"" + std::string(boot::kMaxHealthSectionBytes - 2, 'a') + "\"";
    expectMember(longest, longest);
    expectMember(longest + " ", boot::kJsonNull);
}

/// The maximum number of sections is accepted, one more is refused.
// uses-cert: stamp GOLD DBDF-776A-786D-1D8B
TEST(HealthSectionsTest, RefusesTooManySections)
{
    const auto full = numberedSections(boot::kMaxHealthSections);
    EXPECT_EQ(refusal(pointersTo(full)), std::nullopt);
    const auto over = numberedSections(boot::kMaxHealthSections + 1);
    EXPECT_EQ(refusal(pointersTo(over)), boot::HealthSectionError::TooMany);
}

/// Two sections of the same name would make a duplicate member.
// uses-cert: stamp GOLD 450E-ADE0-A867-B0DD
TEST(HealthSectionsTest, RefusesDuplicateNames)
{
    const FakeSection first{boot_test::kFirstSection, std::nullopt};
    const FakeSection again{boot_test::kFirstSection, std::nullopt};
    const std::array<const boot::IHealthSection*, 2> list{&first, &again};
    EXPECT_EQ(refusal(list), boot::HealthSectionError::DuplicateName);
}

/// A member needs a name.
// uses-cert: stamp GOLD 87B1-4B12-2FE6-8771
TEST(HealthSectionsTest, RefusesAnEmptyName)
{
    const FakeSection section{"", std::nullopt};
    const std::array<const boot::IHealthSection*, 1> list{&section};
    EXPECT_EQ(refusal(list), boot::HealthSectionError::EmptyName);
}

/// A null entry is a composition error, not a crash.
// uses-cert: stamp GOLD D382-9260-CF7C-2CA5
TEST(HealthSectionsTest, RefusesAMissingSection)
{
    const std::array<const boot::IHealthSection*, 1> list{nullptr};
    EXPECT_EQ(refusal(list), boot::HealthSectionError::MissingSection);
}

/// No section can take a reserved name.
// uses-cert: stamp GOLD E690-E6F2-3483-4978
TEST(HealthSectionsTest, RefusesEveryReservedName)
{
    for (const std::string_view name : boot::kReservedHealthNames) {
        expectRefused(name);
    }
}

/// The names of the sections still to come and of the Wi-Fi state.
// uses-cert: stamp GOLD 26DC-2B8B-E642-0395
TEST(HealthSectionsTest, RefusesRadioBtAndWifiState)
{
    expectRefused(boot::kJsonRadioField);
    expectRefused(boot::kJsonBtField);
    expectRefused(boot::kJsonWifiStateField);
}

/// Only the members of the outermost object are listed, whatever the text
/// of the values holds.
// uses-cert: stamp GOLD 2480-578F-FE32-6BAD
TEST(HealthSectionsTest, ListsOnlyTheOuterMemberNames)
{
    EXPECT_EQ(boot_test::memberNames(boot_test::kNestedCard),
              (std::vector<std::string_view>{"outer", "text"}));
}

/// A member the card writes by itself can never be taken by a section.
// uses-cert: stamp GOLD 7444-3229-7274-E3D5
TEST(HealthSectionsTest, ReservesEveryMemberOfTheCard)
{
    expectAllReserved(
        boot::renderHealth(boot::HealthReport{}, sampleBuild()));
}

/// The same holds for the members the app requires.
// uses-cert: stamp GOLD C015-5522-6663-A175
TEST(HealthSectionsTest, ReservesEveryMemberOfTheAppCard)
{
    expectAllReserved(boot::renderHealth(
        boot::HealthReport{}, sampleBuild(), boot::AppIdentity{}));
}

/// The endpoint answers with the sections, with and without identity.
// uses-cert: stamp GOLD 610F-4C7F-13DF-6364
TEST(HealthSectionsTest, EndpointAnswersWithTheSections)
{
    const FakeSection section{boot_test::kFirstSection,
                              boot_test::kLiteralValue};
    const std::array<const boot::IHealthSection*, 1> list{&section};
    const auto sections = boot::HealthSections::create(list);
    ASSERT_TRUE(sections.has_value());
    fakes::FakeHealthSource health;
    boot::HealthEndpoint endpoint{health, sampleBuild(), *sections};

    const auto response =
        endpoint.handle({boot::HttpMethod::Get, "/api/health", {}});

    EXPECT_EQ(response.body, boot::renderHealth(health.report(),
                                                sampleBuild(), *sections));
}

/// The endpoint with identity puts the sections after the app members.
// uses-cert: stamp GOLD FA76-7E16-B015-D5A8
TEST(HealthSectionsTest, EndpointWithIdentityAnswersWithTheSections)
{
    const FakeSection section{boot_test::kFirstSection,
                              boot_test::kLiteralValue};
    const std::array<const boot::IHealthSection*, 1> list{&section};
    const auto sections = boot::HealthSections::create(list);
    ASSERT_TRUE(sections.has_value());
    fakes::FakeHealthSource health;
    const UnreadIdentitySource identity;
    boot::HealthEndpoint endpoint{health, sampleBuild(), identity, *sections};

    const auto response =
        endpoint.handle({boot::HttpMethod::Get, "/api/health", {}});

    EXPECT_EQ(response.body,
              boot::renderHealth(health.report(), sampleBuild(),
                                 identity.identity(), *sections));
}
