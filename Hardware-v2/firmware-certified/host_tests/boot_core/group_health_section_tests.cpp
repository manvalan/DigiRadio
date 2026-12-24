// uses-cert: stamp-file GOLD 4589-86D4-F8A0-856D
/// @file
/// Host tests of the health section composed of parts.

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "api/json_reader.hpp"
#include "boot/group_health_section.hpp"
#include "boot/health_group_constants.hpp"
#include "boot/health_section_constants.hpp"
#include "boot/json_constants.hpp"
#include "group_health_test_constants.hpp"
#include "../section_text.hpp"

namespace {

using boot::GroupHealthError;

/// A part with a chosen name and value.
// uses-cert: stamp GOLD 6A42-FB8C-6B22-2A57
class FakePart final : public boot::IHealthSection {
public:
    /// Part with a name and a value; nullopt is a failed rendering.
    // uses-cert: stamp GOLD 6D22-BA0E-6C47-1D91
    FakePart(std::string_view name, std::optional<std::string> value)
        : name_(name), value_(std::move(value))
    {
    }

    /// The chosen name.
    // uses-cert: stamp GOLD B79F-8392-5605-7374
    [[nodiscard]] boot::SectionName name() const override
    {
        return boot::SectionName::check(name_).value();
    }

    /// The chosen value.
    // uses-cert: stamp GOLD E342-8D72-8694-31C1
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override
    {
        return value_.and_then(boot::sectionValueOrNone);
    }

private:
    std::string name_;
    std::optional<std::string> value_;
};

/// A JSON string that is exactly this many bytes long.
// uses-cert: stamp GOLD E5D6-D3DE-0F5B-1399
std::string textOfBytes(std::size_t bytes)
{
    return std::string(boot::kJsonQuote) +
           std::string(bytes - 2, 'x') + boot::kJsonQuote;
}

/// Pointers to the parts, in their order.
// uses-cert: stamp GOLD B65A-BF48-6881-C0FA
std::vector<const boot::IHealthSection*> pointersTo(
    const std::vector<FakePart>& parts)
{
    std::vector<const boot::IHealthSection*> pointers;
    for (const FakePart& part : parts) {
        pointers.push_back(&part);
    }
    return pointers;
}

/// The given number of parts named by one letter, all with the same value.
// uses-cert: stamp GOLD 96CC-996F-8823-B4C8
std::vector<FakePart> plainParts(std::size_t count, const std::string& value)
{
    std::vector<FakePart> parts;
    for (const auto name :
         std::span(boot_test::kPlainNames).first(count)) {
        parts.emplace_back(name, value);
    }
    return parts;
}

/// One part per name, each with a value of the matching length.
// uses-cert: stamp GOLD 1350-1801-D018-1410
std::vector<FakePart> sizedParts(std::span<const std::string_view> names,
                                 std::span<const std::size_t> bytes)
{
    std::vector<FakePart> parts;
    for (std::size_t index = 0; index < names.size(); ++index) {
        parts.emplace_back(names[index], textOfBytes(bytes[index]));
    }
    return parts;
}

/// Why the group of these parts is refused; nullopt when it is accepted.
// uses-cert: stamp GOLD F14D-4CEB-E2D6-E68F
std::optional<GroupHealthError> refusal(
    std::span<const boot::IHealthSection* const> parts,
    boot::SectionName name = boot::SectionName::fixed(
        boot_test::kGroupName))
{
    const auto group = boot::GroupHealthSection::make(name, parts);
    if (group.has_value()) {
        return std::nullopt;
    }
    return group.error();
}

/// The value written by the group of these parts, which must be accepted.
// uses-cert: stamp GOLD 7EA3-41E3-52B2-7B5E
std::string valueOf(const std::vector<FakePart>& parts)
{
    const auto group = boot::GroupHealthSection::make(
        boot::SectionName::fixed(boot_test::kGroupName),
                                                      pointersTo(parts));
    EXPECT_TRUE(group.has_value());
    return boot_test::textOf(group->renderValue()).value_or(std::string{});
}

/// The two sample parts, the first with the given value.
// uses-cert: stamp GOLD 5A00-0D9B-9BD7-8057
std::vector<FakePart> samplePair(std::optional<std::string> first)
{
    return {FakePart(boot_test::kServicesNames.front(), std::move(first)),
            FakePart("clock", boot_test::kSecondPartValue)};
}

}  // namespace

// uses-cert: stamp GOLD 01BA-53B7-6DA0-364C
TEST(GroupHealthSection, KeepsItsNameAndWritesThePartsInOrder)
{
    const auto parts = samplePair(boot_test::kFirstPartValue);
    const auto pointers = pointersTo(parts);
    const auto group = boot::GroupHealthSection::make(
        boot::SectionName::fixed(boot_test::kGroupName),
                                                      pointers);
    ASSERT_TRUE(group.has_value());
    EXPECT_EQ(group->name().text(), boot_test::kGroupName);
    EXPECT_EQ(boot_test::textOf(group->renderValue()),
              boot_test::kTwoPartsObject);
}

// uses-cert: stamp GOLD A12F-F3D1-F6BE-AFA9
TEST(GroupHealthSection, WithoutPartsIsAnEmptyObject)
{
    EXPECT_EQ(valueOf({}), "{}");
}

// uses-cert: stamp GOLD 538D-1FDF-3AA0-BFF8
TEST(GroupHealthSection, TakesSevenPartsAndRefusesEight)
{
    const auto seven = plainParts(boot::kMaxHealthParts, "true");
    EXPECT_EQ(refusal(pointersTo(seven)), std::nullopt);
    const auto eight = plainParts(boot_test::kPlainNames.size(), "true");
    EXPECT_EQ(refusal(pointersTo(eight)), GroupHealthError::TooMany);
}

// uses-cert: stamp GOLD C2A4-1A0B-7E65-E018
TEST(GroupHealthSection, RefusesAMissingPart)
{
    const std::vector<const boot::IHealthSection*> parts{nullptr};
    EXPECT_EQ(refusal(parts), GroupHealthError::MissingSection);
}

// uses-cert: stamp GOLD DCBF-32A9-C565-E745
TEST(GroupHealthSection, RefusesDoublePartNames)
{
    const FakePart part("a", "true");
    const std::vector<const boot::IHealthSection*> twice{&part, &part};
    EXPECT_EQ(refusal(twice), GroupHealthError::DuplicateName);
}

/// The names refused by the group before are not names at all.
// uses-cert: stamp GOLD F6C7-7CDB-84C6-2CE3
TEST(GroupHealthSection, EmptyAndTooLongNamesCannotBeMade)
{
    EXPECT_EQ(boot::SectionName::check("").error(),
              boot::SectionNameError::Empty);
    EXPECT_EQ(
        boot::SectionName::check(boot_test::kTooLongPartName).error(),
        boot::SectionNameError::TooLong);
}

// uses-cert: stamp GOLD 1603-60A5-3C35-A94B
TEST(GroupHealthSection, RefusesPartsWhoseQuotasDoNotFit)
{
    std::vector<FakePart> parts;
    for (const auto name : boot_test::kOverflowNames) {
        parts.emplace_back(name, "true");
    }
    EXPECT_EQ(refusal(pointersTo(parts)), GroupHealthError::QuotaOverflow);
}

// uses-cert: stamp GOLD E72E-C50E-EB54-2192
TEST(GroupHealthSection, AFailedOrEmptyPartIsNullAndTheOthersStay)
{
    EXPECT_EQ(valueOf(samplePair(std::nullopt)), boot_test::kFirstNullObject);
    EXPECT_EQ(valueOf(samplePair("")), boot_test::kFirstNullObject);
}

// uses-cert: stamp GOLD DFF5-B9CD-54C3-9CAE
TEST(GroupHealthSection, APlannedPartOverItsQuotaIsNull)
{
    const std::string fits = textOfBytes(boot_test::kPlaybackValueBytes);
    EXPECT_EQ(valueOf({FakePart("playback", fits)}),
              "{\"playback\":" + fits + "}");
    const std::string over = textOfBytes(boot_test::kPlaybackValueBytes + 1);
    EXPECT_EQ(valueOf({FakePart("playback", over)}), "{\"playback\":null}");
}

// uses-cert: stamp GOLD 5B46-548E-A0F1-2EDD
TEST(GroupHealthSection, SevenPartsAtTheirShareFitInOneSection)
{
    const std::string most = textOfBytes(boot_test::kSevenPartsValueBytes);
    const auto text = valueOf(plainParts(boot::kMaxHealthParts, most));
    EXPECT_LE(text.size(), boot::kMaxHealthSectionBytes);
    EXPECT_TRUE(api::JsonReader::parse(std::string_view(text))) << text;
    EXPECT_EQ(text.find(boot::kJsonNull), std::string::npos);
}

// uses-cert: stamp GOLD B221-2E2B-EA51-37AC
TEST(GroupHealthSection, AnOversizePartLeavesTheOtherSixIntact)
{
    const std::string most = textOfBytes(boot_test::kSevenPartsValueBytes);
    auto parts = plainParts(boot::kMaxHealthParts, most);
    const std::string intact = valueOf(parts);
    parts.front() = FakePart(
        "a", textOfBytes(boot_test::kSevenPartsValueBytes + 1));
    std::string expected = intact;
    expected.replace(expected.find(most), most.size(), boot::kJsonNull);
    EXPECT_EQ(valueOf(parts), expected);
}

// uses-cert: stamp GOLD EE44-EB9C-D492-39C3
TEST(GroupHealthSection, ThePlannedServicesGroupFitsAtFullQuotas)
{
    const auto text = valueOf(sizedParts(boot_test::kServicesNames,
                                         boot_test::kServicesValueBytes));
    EXPECT_LE(text.size(), boot::kMaxHealthSectionBytes);
    EXPECT_TRUE(api::JsonReader::parse(std::string_view(text))) << text;
    EXPECT_EQ(text.find(boot::kJsonNull), std::string::npos);
}

// uses-cert: stamp GOLD 2D14-51C0-A0FE-BBB8
TEST(GroupHealthSection, ThePlannedAudioGroupFitsAtFullQuotas)
{
    const auto text = valueOf(
        sizedParts(boot_test::kAudioNames, boot_test::kAudioValueBytes));
    EXPECT_LE(text.size(), boot::kMaxHealthSectionBytes);
    EXPECT_TRUE(api::JsonReader::parse(std::string_view(text))) << text;
    EXPECT_EQ(text.find(boot::kJsonNull), std::string::npos);
}
