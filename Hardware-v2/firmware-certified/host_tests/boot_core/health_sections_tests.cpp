// uses-cert: stamp-file GOLD D959-96BB-8AE7-84A7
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
// uses-cert: stamp GOLD A8AC-33EB-1255-3E99
class UnreadIdentitySource final : public boot::IAppIdentitySource {
public:
    /// The empty identity.
    // uses-cert: stamp GOLD BCB1-3754-0E95-C83F
    [[nodiscard]] boot::AppIdentity identity() const override { return {}; }
};

/// The card with the given sections, which must be accepted.
// uses-cert: stamp GOLD 08A6-B6B0-A439-23A4
std::string cardWith(std::span<const boot::IHealthSection* const> list)
{
    const auto sections = boot::HealthSections::create(list);
    EXPECT_TRUE(sections.has_value());
    return boot::renderHealth(boot::HealthReport{}, sectionsBuild(),
                              sections.value_or(boot::HealthSections{}));
}

/// The card with no section, without its closing brace.
// uses-cert: stamp GOLD E96C-AAC9-F2A7-6F5E
std::string openCard()
{
    std::string card =
        boot::renderHealth(boot::HealthReport{}, sectionsBuild());
    card.pop_back();
    return card;
}

/// The text of one member appended after another.
// uses-cert: stamp GOLD 2E00-5228-FD32-E22B
std::string appended(std::string_view name, std::string_view value)
{
    return std::string(",\"") + std::string(name) + "\":" +
           std::string(value);
}

/// The card with one section of the given value is the plain card followed
/// by the expected member, and is valid JSON.
// uses-cert: stamp GOLD EF06-EADD-BC4B-680E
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
// uses-cert: stamp GOLD 09C5-CF6D-063F-FF84
std::vector<FakeSection> numberedSections(std::size_t count)
{
    std::vector<FakeSection> sections;
    for (std::size_t index = 0; index < count; ++index) {
        sections.emplace_back("s" + std::to_string(index), std::nullopt);
    }
    return sections;
}

/// The pointers to the sections, as the composition gives them.
// uses-cert: stamp GOLD A245-57BE-574F-5134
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
// uses-cert: stamp GOLD 4F14-2EFB-B252-00A6
std::string longestValue()
{
    return "\"" + std::string(boot::kMaxHealthSectionBytes - 2, 'a') + "\"";
}

/// A text of the given length whose every character must be escaped.
// uses-cert: stamp GOLD 81B6-1DEF-65FB-F07F
std::string quotes(std::size_t length)
{
    return std::string(length, '"');
}

/// The radio facts with the longest texts and numbers.
// uses-cert: stamp GOLD 568D-2E2E-D926-D129
boot::RadioHealth longestRadio()
{
    boot::LinkInfo link{};
    link.rssi = core::Level<core::dBm>{
        std::numeric_limits<std::int8_t>::min()};
    link.channel = std::numeric_limits<std::uint8_t>::max();
    link.powerSave = boot::StationPowerSave::MinModem;
    const boot::RoamStats roam{std::numeric_limits<std::uint32_t>::max(),
                               boot::BootError::ScanFailed};
    return {link, roam, boot::BleStatus::TransportFailed};
}

/// The report whose card is the longest.
// uses-cert: stamp GOLD 9C4E-397B-64C9-41BF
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
// uses-cert: stamp GOLD 4560-01C0-EF40-4E80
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
// uses-cert: stamp GOLD 55C1-5EFD-E0F4-1194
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
// uses-cert: stamp GOLD 3957-9450-19D8-4DE3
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
// uses-cert: stamp GOLD F9C1-A96C-EFB6-4890
bool isJsonValue(const std::string& value)
{
    const std::string object = "{\"v\":" + value + "}";
    return api::JsonReader::parse(object).has_value();
}

/// Whether the card is one JSON value for the core recogniser.
// uses-cert: stamp GOLD 9010-B23B-F7EE-3702
bool isWholeCard(const std::string& card)
{
    constexpr core::json::Limits kLimits{
        core::Size<core::bytes>{boot::kMaxHealthBodyBytes},
        core::json::NestingDepth::fixed(boot_test::kCardDepthLimit),
        core::json::MemberCount::fixed(boot_test::kCardMemberLimit)};
    return core::json::recognize(card, kLimits).has_value();
}

/// The longest card with the app members and no section.
// uses-cert: stamp GOLD 7F5A-A7CC-D0BA-9DD8
std::string longestAppCard()
{
    return boot::renderHealth(longestReport(),
                              {quotes(boot::kMaxHealthFirmwareBytes)},
                              longestIdentity());
}

/// Two sections of the longest value on a card filled, through the
/// firmware name, until only the first fits, plus the extra bytes.
// uses-cert: stamp GOLD BE0C-EE44-EC58-66BF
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
// uses-cert: stamp GOLD 88DB-597E-6555-8CF9
std::vector<FakeSection> twoLongSections()
{
    return {FakeSection{boot_test::kFirstSection, longestValue()},
            FakeSection{boot_test::kSecondSection, longestValue()}};
}

}  // namespace

/// With no section the card is byte for byte the one of before.
// uses-cert: stamp GOLD 0C0B-B68E-F873-E690
TEST(HealthSectionsTest, NoSectionLeavesTheCardUnchanged)
{
    EXPECT_EQ(cardWith({}), openCard() + "}");
}

/// With the identity too, no section changes nothing.
// uses-cert: stamp GOLD 8EFC-2201-B929-EA02
TEST(HealthSectionsTest, NoSectionLeavesTheAppCardUnchanged)
{
    const boot::AppIdentity identity{};
    EXPECT_EQ(boot::renderHealth(boot::HealthReport{}, sectionsBuild(),
                                 identity, boot::HealthSections{}),
              boot::renderHealth(boot::HealthReport{}, sectionsBuild(),
                                 identity));
}

/// Sections come after every member, in the order of registration.
// uses-cert: stamp GOLD 7B75-3108-CDED-B927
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
// uses-cert: stamp GOLD B403-7871-780B-CCC7
TEST(HealthSectionsTest, WritesEveryKindOfValue)
{
    expectMember(boot_test::kObjectValue, boot_test::kObjectValue);
    expectMember(boot_test::kArrayValue, boot_test::kArrayValue);
    expectMember(boot_test::kStringValue, boot_test::kStringValue);
    expectMember(boot_test::kLiteralValue, boot_test::kLiteralValue);
}

/// A failed or empty value is null and the card stays valid.
// uses-cert: stamp GOLD 5074-CD68-8BBC-F9BF
TEST(HealthSectionsTest, FailedOrEmptyValueIsNull)
{
    expectMember(std::nullopt, boot::kJsonNull);
    expectMember(std::string{}, boot::kJsonNull);
}

/// Whatever text a section writes that is not JSON, its member is null and
/// the whole card stays one value.
// uses-cert: stamp GOLD C2EC-10F3-FFF4-424C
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
// uses-cert: stamp GOLD 70CF-3749-FF04-9D7C
TEST(HealthSectionsTest, OversizeValueIsNull)
{
    const std::string longest =
        "\"" + std::string(boot::kMaxHealthSectionBytes - 2, 'a') + "\"";
    expectMember(longest, longest);
    expectMember(longest + " ", boot::kJsonNull);
}

/// The maximum number of sections is accepted, one more is refused.
// uses-cert: stamp GOLD 2689-99E9-4D5F-D795
TEST(HealthSectionsTest, RefusesTooManySections)
{
    const auto full = numberedSections(boot::kMaxHealthSections);
    EXPECT_EQ(refusal(pointersTo(full)), std::nullopt);
    const auto over = numberedSections(boot::kMaxHealthSections + 1);
    EXPECT_EQ(refusal(pointersTo(over)), boot::HealthSectionError::TooMany);
}

/// Fourteen sections, and the body limit that comes with them.
// uses-cert: stamp GOLD CFB2-EBE9-849A-B53D
TEST(HealthSectionsTest, TakesFourteenSections)
{
    EXPECT_EQ(boot::kMaxHealthSections, boot_test::kPinnedHealthSections);
    EXPECT_EQ(boot::kMaxHealthBodyBytes, boot_test::kPinnedHealthBodyBytes);
}

/// Two sections of the same name would make a duplicate member.
// uses-cert: stamp GOLD B2E9-502D-5F02-A363
TEST(HealthSectionsTest, RefusesDuplicateNames)
{
    const FakeSection first{boot_test::kFirstSection, std::nullopt};
    const FakeSection again{boot_test::kFirstSection, std::nullopt};
    const std::array<const boot::IHealthSection*, 2> list{&first, &again};
    EXPECT_EQ(refusal(list), boot::HealthSectionError::DuplicateName);
}

/// A null entry is a composition error, not a crash.
// uses-cert: stamp GOLD 20C6-CFB8-CA38-B07D
TEST(HealthSectionsTest, RefusesAMissingSection)
{
    const std::array<const boot::IHealthSection*, 1> list{nullptr};
    EXPECT_EQ(refusal(list), boot::HealthSectionError::MissingSection);
}

/// The endpoint answers with the sections, with and without identity.
// uses-cert: stamp GOLD 2865-0E75-EC0A-67CD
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
// uses-cert: stamp GOLD C4A8-1EDA-0E14-640E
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
// uses-cert: stamp GOLD C2DA-1717-0592-A4C4
TEST(HealthSectionsTest, LongestCardFitsItsShare)
{
    const std::string card = boot::renderHealth(
        longestReport(), {quotes(boot::kMaxHealthFirmwareBytes)});
    const std::string app = longestAppCard();
    EXPECT_LE(card.size(), boot::kMaxHealthCardBytes);
    EXPECT_LE(app.size() - card.size(), boot::kMaxHealthAppBytes);
}

/// The card and the app members share one budget: moving bytes from one to
/// the other leaves the limit of the body as it was.
// uses-cert: stamp GOLD BA90-AAFF-8098-B984
TEST(HealthSectionsTest, TheSharesAddUpToTheSameBody)
{
    EXPECT_EQ(boot::kMaxHealthCardBytes + boot::kMaxHealthAppBytes,
              boot_test::kCardAndAppBytes);
    EXPECT_EQ(boot::kMaxHealthBodyBytes, boot_test::kHealthBodyBytes);
}

/// The worst case of all: every section is written whole, within the limit.
/// The body is over the limit of api::JsonReader, so its validity is shown
/// by parts: the card parses, each value parses, and the body is exactly
/// the card followed by the members.
// uses-cert: stamp GOLD 8480-F5EE-8EDF-08AF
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
    EXPECT_EQ(sections.size(), boot_test::kPinnedHealthSections);
    EXPECT_LE(body.size(), boot::kMaxHealthBodyBytes);
    EXPECT_GT(body.size(), boot_test::kThirteenSectionsBodyBytes);
}

/// A section that would pass the limit is null, never cut.
// uses-cert: stamp GOLD B269-9CA2-C25D-6530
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
// uses-cert: stamp GOLD 10B9-9BCD-4487-56D7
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
