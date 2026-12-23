// uses-cert: stamp-file GOLD C7BE-3371-4A0F-8AF2
/// @file
/// Host tests of the sections the chapters add to the health card.

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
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
#include "boot/json_writer.hpp"
#include "core/json.hpp"
#include "fake_health_section.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "health_sections_test_constants.hpp"
#include "../section_text.hpp"

namespace {

using boot_test::FakeSection;
using boot_test::refusal;
using boot_test::sectionsBuild;

/// A source that answers an identity that was never read.
// uses-cert: stamp GOLD B6D1-00B8-EF83-4B30
class UnreadIdentitySource final : public boot::IAppIdentitySource {
public:
    /// The empty identity.
    // uses-cert: stamp GOLD 1989-FFC0-0D75-B295
    [[nodiscard]] boot::AppIdentity identity() const override { return {}; }
};

/// The card with the given sections, which must be accepted.
// uses-cert: stamp GOLD 764E-6AF9-D61F-D9DF
std::string cardWith(std::span<const boot::IHealthSection* const> list)
{
    const auto sections = boot::HealthSections::create(list);
    EXPECT_TRUE(sections.has_value());
    return boot::renderHealth(boot::HealthReport{}, sectionsBuild(),
                              sections.value_or(boot::HealthSections{}));
}

/// The card with no section, without its closing brace.
// uses-cert: stamp GOLD 769C-71DC-43B7-27E0
std::string openCard()
{
    std::string card =
        boot::renderHealth(boot::HealthReport{}, sectionsBuild());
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

/// A string value of exactly the longest allowed length.
// uses-cert: stamp GOLD 4C2E-EBBC-4BD3-FD33
std::string longestValue()
{
    return "\"" + std::string(boot::kMaxHealthSectionBytes - 2, 'a') + "\"";
}

/// A text of the given length whose every character must be escaped.
// uses-cert: stamp GOLD 0999-360E-3A7C-5302
std::string quotes(std::size_t length)
{
    return std::string(length, '"');
}

/// The radio facts with the longest texts and numbers.
// uses-cert: stamp GOLD E3CC-3D50-F1D8-79A0
boot::RadioHealth longestRadio()
{
    boot::LinkInfo link{};
    link.rssi = core::Level<core::dBm>{
        std::numeric_limits<std::int8_t>::min()};
    link.channel = std::numeric_limits<std::uint8_t>::max();
    const boot::RoamStats roam{std::numeric_limits<std::uint32_t>::max(),
                               boot::BootError::ScanFailed};
    return {link, roam, boot::BleStatus::TransportFailed};
}

/// The report whose card is the longest.
// uses-cert: stamp GOLD 5EB1-86B0-41EE-9709
boot::HealthReport longestReport()
{
    boot::HealthReport report{};
    report.snapshot.uptime = core::Instant<core::ms>{core::Delay<core::ms>{
        std::numeric_limits<std::int64_t>::max()}};
    report.snapshot.historyWrite = boot::HistoryHealth::WriteFailed;
    report.reset = boot::ResetKind::DeepSleep;
    report.abnormalCount = std::numeric_limits<std::uint8_t>::max();
    report.historyError = boot::HistoryError::WriteFailed;
    report.slot.index =
        boot::SlotNumber{std::numeric_limits<std::uint8_t>::max()};
    report.slot.content = boot::SlotContent::Production;
    report.radio = longestRadio();
    return report;
}

/// The identity whose app members are the longest.
// uses-cert: stamp GOLD 0E4F-E7CA-8489-45CE
boot::AppIdentity longestIdentity()
{
    boot::AppIdentity identity{};
    identity.eui64.emplace();
    identity.eui64->fill(1);
    identity.image.version = quotes(boot::kMaxHealthImageVersionBytes);
    identity.image.elfSha.emplace();
    return identity;
}

/// As many sections as allowed, with the longest names a section can
/// take and the longest value.
// uses-cert: stamp GOLD DC9D-1D0D-300B-82E1
std::vector<FakeSection> longestSections()
{
    std::vector<FakeSection> sections;
    for (std::size_t index = 0; index < boot::kMaxHealthSections; ++index) {
        std::string name(boot::kMaxHealthSectionNameBytes - 1, 'n');
        name += static_cast<char>('a' + index);
        sections.emplace_back(name, longestValue());
    }
    return sections;
}

/// The members of the sections as the card must write them.
// uses-cert: stamp GOLD 16A4-B63F-ED6C-622E
std::string membersOf(const std::vector<FakeSection>& sections)
{
    std::string members;
    for (const FakeSection& section : sections) {
        members += "," + boot::quoteJsonText(section.name().text()) + ":" +
                   boot_test::textOf(section.renderValue())
                       .value_or(boot::kJsonNull);
    }
    return members;
}

/// Whether the reader accepts the value as a member of an object.
// uses-cert: stamp GOLD 6125-34CD-E352-4AD4
bool isJsonValue(const std::string& value)
{
    const std::string object = "{\"v\":" + value + "}";
    return api::JsonReader::parse(object).has_value();
}

/// Whether the card is one JSON value for the core recogniser.
// uses-cert: stamp GOLD F47F-5681-3B6A-BB86
bool isWholeCard(const std::string& card)
{
    constexpr core::json::Limits kLimits{
        core::Size<core::bytes>{boot::kMaxHealthBodyBytes},
        core::json::NestingDepth::fixed(boot_test::kCardDepthLimit),
        core::json::MemberCount::fixed(boot_test::kCardMemberLimit)};
    return core::json::recognize(card, kLimits).has_value();
}

/// The longest card with the app members and no section.
// uses-cert: stamp GOLD 8117-59C9-6689-066E
std::string longestAppCard()
{
    return boot::renderHealth(longestReport(),
                              {quotes(boot::kMaxHealthFirmwareBytes)},
                              longestIdentity());
}

/// Two sections of the longest value on a card filled, through the
/// firmware name, until only the first fits, plus the extra bytes.
// uses-cert: stamp GOLD A5A2-04C3-05C7-127D
std::string crowdedCard(std::size_t extra,
                        const std::vector<FakeSection>& sections)
{
    const std::size_t taken =
        boot::renderHealth(boot::HealthReport{}, {""}).size() +
        membersOf({sections.front()}).size() +
        boot::kMaxHealthNullMemberBytes;
    const boot::BuildInfo build{
        std::string(boot::kMaxHealthBodyBytes - taken + extra, 'x')};
    const auto list = pointersTo(sections);
    const auto accepted = boot::HealthSections::create(list);
    EXPECT_TRUE(accepted.has_value());
    return boot::renderHealth(boot::HealthReport{}, build,
                              accepted.value_or(boot::HealthSections{}));
}

/// Two sections with the longest value.
// uses-cert: stamp GOLD E642-452B-0DB1-933C
std::vector<FakeSection> twoLongSections()
{
    return {FakeSection{boot_test::kFirstSection, longestValue()},
            FakeSection{boot_test::kSecondSection, longestValue()}};
}

}  // namespace

/// With no section the card is byte for byte the one of before.
// uses-cert: stamp GOLD A550-59D2-9C4E-04B2
TEST(HealthSectionsTest, NoSectionLeavesTheCardUnchanged)
{
    EXPECT_EQ(cardWith({}), openCard() + "}");
}

/// With the identity too, no section changes nothing.
// uses-cert: stamp GOLD CC3D-9EE3-C3D8-4406
TEST(HealthSectionsTest, NoSectionLeavesTheAppCardUnchanged)
{
    const boot::AppIdentity identity{};
    EXPECT_EQ(boot::renderHealth(boot::HealthReport{}, sectionsBuild(),
                                 identity, boot::HealthSections{}),
              boot::renderHealth(boot::HealthReport{}, sectionsBuild(),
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

/// Whatever text a section writes that is not JSON, its member is null and
/// the whole card stays one value.
// uses-cert: stamp GOLD F847-D533-2383-10FD
TEST(HealthSectionsTest, ValueThatIsNotJsonIsNull)
{
    const std::string expected =
        openCard() +
        appended(boot_test::kFirstSection, boot::kJsonNull) + "}";
    for (const char* value : boot_test::kNotJsonValues) {
        const FakeSection section{boot_test::kFirstSection, value};
        const std::array<const boot::IHealthSection*, 1> list{&section};
        const std::string card = cardWith(list);
        EXPECT_EQ(card, expected) << value;
        EXPECT_TRUE(isWholeCard(card)) << card;
    }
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

/// A null entry is a composition error, not a crash.
// uses-cert: stamp GOLD D382-9260-CF7C-2CA5
TEST(HealthSectionsTest, RefusesAMissingSection)
{
    const std::array<const boot::IHealthSection*, 1> list{nullptr};
    EXPECT_EQ(refusal(list), boot::HealthSectionError::MissingSection);
}

/// The endpoint answers with the sections, with and without identity.
// uses-cert: stamp GOLD 70DD-6E3E-053D-82EB
TEST(HealthSectionsTest, EndpointAnswersWithTheSections)
{
    const FakeSection section{boot_test::kFirstSection,
                              boot_test::kLiteralValue};
    const std::array<const boot::IHealthSection*, 1> list{&section};
    const auto sections = boot::HealthSections::create(list);
    ASSERT_TRUE(sections.has_value());
    fakes::FakeHealthSource health;
    boot::HealthEndpoint endpoint{health, sectionsBuild(), *sections};

    const auto response =
        endpoint.handle({boot::HttpMethod::Get, "/api/health", {}});

    EXPECT_EQ(response.body, boot::renderHealth(health.report(),
                                                sectionsBuild(), *sections));
}

/// The endpoint with identity puts the sections after the app members.
// uses-cert: stamp GOLD 183A-03E6-E9CC-38EB
TEST(HealthSectionsTest, EndpointWithIdentityAnswersWithTheSections)
{
    const FakeSection section{boot_test::kFirstSection,
                              boot_test::kLiteralValue};
    const std::array<const boot::IHealthSection*, 1> list{&section};
    const auto sections = boot::HealthSections::create(list);
    ASSERT_TRUE(sections.has_value());
    fakes::FakeHealthSource health;
    const UnreadIdentitySource identity;
    boot::HealthEndpoint endpoint{health, sectionsBuild(), identity, *sections};

    const auto response =
        endpoint.handle({boot::HttpMethod::Get, "/api/health", {}});

    EXPECT_EQ(response.body,
              boot::renderHealth(health.report(), sectionsBuild(),
                                 identity.identity(), *sections));
}

/// The longest card and app members stay within their shares of the limit.
// uses-cert: stamp GOLD 056E-C7E2-8805-5891
TEST(HealthSectionsTest, LongestCardFitsItsShare)
{
    const std::string card = boot::renderHealth(
        longestReport(), {quotes(boot::kMaxHealthFirmwareBytes)});
    const std::string app = longestAppCard();
    EXPECT_LE(card.size(), boot::kMaxHealthCardBytes);
    EXPECT_LE(app.size() - card.size(), boot::kMaxHealthAppBytes);
}

/// The worst case of all: every section is written whole, within the limit.
/// The body is over the limit of api::JsonReader, so its validity is shown
/// by parts: the card parses, each value parses, and the body is exactly
/// the card followed by the members.
// uses-cert: stamp GOLD FE7B-B5F3-E316-6966
TEST(HealthSectionsTest, LongestBodyKeepsEverySectionWhole)
{
    const auto sections = longestSections();
    const auto list = pointersTo(sections);
    const auto accepted = boot::HealthSections::create(list);
    ASSERT_TRUE(accepted.has_value());

    const std::string body = boot::renderHealth(
        longestReport(), {quotes(boot::kMaxHealthFirmwareBytes)},
        longestIdentity(), *accepted);

    std::string card = longestAppCard();
    EXPECT_TRUE(api::JsonReader::parse(card).has_value()) << card;
    EXPECT_TRUE(isJsonValue(longestValue()));
    card.pop_back();
    EXPECT_EQ(body, card + membersOf(sections) + "}");
    EXPECT_LE(body.size(), boot::kMaxHealthBodyBytes);
}

/// A section that would pass the limit is null, never cut.
// uses-cert: stamp GOLD 93FA-77D4-A35D-661D
TEST(HealthSectionsTest, SectionPastTheBodyLimitIsNull)
{
    const auto sections = twoLongSections();

    const std::string body = crowdedCard(0, sections);

    const std::string expected =
        membersOf({sections.front()}) +
        appended(boot_test::kSecondSection, boot::kJsonNull) + "}";
    EXPECT_TRUE(body.ends_with(expected));
    EXPECT_LE(body.size(), boot::kMaxHealthBodyBytes);
}

/// One byte more on the card and the first section no longer fits.
// uses-cert: stamp GOLD AB57-D564-7BD3-617E
TEST(HealthSectionsTest, LimitKeepsRoomForTheLaterSections)
{
    const auto sections = twoLongSections();

    const std::string body = crowdedCard(1, sections);

    EXPECT_TRUE(body.ends_with(
        appended(boot_test::kFirstSection, boot::kJsonNull) +
        membersOf({sections.back()}) + "}"))
        << body.size();
    EXPECT_LE(body.size(), boot::kMaxHealthBodyBytes);
}
