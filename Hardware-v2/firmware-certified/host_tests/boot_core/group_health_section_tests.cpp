// uses-cert: stamp-file GOLD F400-4312-68ED-E038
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

namespace {

using boot::HealthSectionError;

/// A part with a chosen name and value.
// uses-cert: stamp GOLD 93A9-2C90-D549-62E2
class FakePart final : public boot::IHealthSection {
public:
    /// Part with a name and a value; nullopt is a failed rendering.
    // uses-cert: stamp GOLD 7BC0-C203-1472-97D7
    FakePart(std::string_view name, std::optional<std::string> value)
        : name_(name), value_(std::move(value))
    {
    }

    /// The chosen name.
    // uses-cert: stamp GOLD 22D9-F5E4-3F32-6724
    [[nodiscard]] std::string_view name() const override { return name_; }

    /// The chosen value.
    // uses-cert: stamp GOLD 5C08-1B8F-8314-D1BB
    [[nodiscard]] std::optional<std::string> renderValue() const override
    {
        return value_;
    }

private:
    std::string name_;
    std::optional<std::string> value_;
};

/// A JSON string that is exactly this many bytes long.
// uses-cert: stamp GOLD 9A90-F333-E26B-BF98
std::string textOfBytes(std::size_t bytes)
{
    return std::string(boot::kJsonQuote) +
           std::string(bytes - 2, 'x') + boot::kJsonQuote;
}

/// Pointers to the parts, in their order.
// uses-cert: stamp GOLD 4F44-7F68-EADE-AE84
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
// uses-cert: stamp GOLD 35BA-F894-5A2D-5EE5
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
// uses-cert: stamp GOLD 39B4-A3EC-6A17-D49C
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
// uses-cert: stamp GOLD A1DD-741A-45B0-90B6
std::optional<HealthSectionError> refusal(
    std::span<const boot::IHealthSection* const> parts,
    std::string_view name = boot_test::kGroupName)
{
    const auto group = boot::GroupHealthSection::make(name, parts);
    if (group.has_value()) {
        return std::nullopt;
    }
    return group.error();
}

/// The value written by the group of these parts, which must be accepted.
// uses-cert: stamp GOLD C7A1-CC2C-272D-0E26
std::string valueOf(const std::vector<FakePart>& parts)
{
    const auto group = boot::GroupHealthSection::make(boot_test::kGroupName,
                                                      pointersTo(parts));
    EXPECT_TRUE(group.has_value());
    return group->renderValue().value_or(std::string{});
}

/// The two sample parts, the first with the given value.
// uses-cert: stamp GOLD FF55-206C-62B4-B6DC
std::vector<FakePart> samplePair(std::optional<std::string> first)
{
    return {FakePart(boot_test::kServicesNames.front(), std::move(first)),
            FakePart("clock", boot_test::kSecondPartValue)};
}

}  // namespace

// uses-cert: stamp GOLD 1200-D31E-24B1-55B4
TEST(GroupHealthSection, KeepsItsNameAndWritesThePartsInOrder)
{
    const auto parts = samplePair(boot_test::kFirstPartValue);
    const auto pointers = pointersTo(parts);
    const auto group = boot::GroupHealthSection::make(boot_test::kGroupName,
                                                      pointers);
    ASSERT_TRUE(group.has_value());
    EXPECT_EQ(group->name(), boot_test::kGroupName);
    EXPECT_EQ(group->renderValue(), boot_test::kTwoPartsObject);
}

// uses-cert: stamp GOLD 0C9B-3B1F-5EE2-F748
TEST(GroupHealthSection, WithoutPartsIsAnEmptyObject)
{
    EXPECT_EQ(valueOf({}), "{}");
}

// uses-cert: stamp GOLD 2CB9-79CF-ECC3-E636
TEST(GroupHealthSection, TakesSevenPartsAndRefusesEight)
{
    const auto seven = plainParts(boot::kMaxHealthParts, "true");
    EXPECT_EQ(refusal(pointersTo(seven)), std::nullopt);
    const auto eight = plainParts(boot_test::kPlainNames.size(), "true");
    EXPECT_EQ(refusal(pointersTo(eight)), HealthSectionError::TooMany);
}

// uses-cert: stamp GOLD 29F3-59CF-0215-4BDC
TEST(GroupHealthSection, RefusesAMissingPart)
{
    const std::vector<const boot::IHealthSection*> parts{nullptr};
    EXPECT_EQ(refusal(parts), HealthSectionError::MissingSection);
}

// uses-cert: stamp GOLD D581-765B-CA39-5F39
TEST(GroupHealthSection, RefusesEmptyNames)
{
    EXPECT_EQ(refusal({}, ""), HealthSectionError::EmptyName);
    const FakePart nameless("", "true");
    const std::vector<const boot::IHealthSection*> parts{&nameless};
    EXPECT_EQ(refusal(parts), HealthSectionError::EmptyName);
}

// uses-cert: stamp GOLD 6F13-34A7-0BA4-9626
TEST(GroupHealthSection, RefusesDoubleAndTooLongPartNames)
{
    const FakePart part("a", "true");
    const std::vector<const boot::IHealthSection*> twice{&part, &part};
    EXPECT_EQ(refusal(twice), HealthSectionError::DuplicateName);
    const FakePart longNamed(boot_test::kTooLongPartName, "true");
    const std::vector<const boot::IHealthSection*> parts{&longNamed};
    EXPECT_EQ(refusal(parts), HealthSectionError::NameTooLong);
}

// uses-cert: stamp GOLD F57E-0171-2350-EFE2
TEST(GroupHealthSection, RefusesPartsWhoseQuotasDoNotFit)
{
    std::vector<FakePart> parts;
    for (const auto name : boot_test::kOverflowNames) {
        parts.emplace_back(name, "true");
    }
    EXPECT_EQ(refusal(pointersTo(parts)), HealthSectionError::QuotaOverflow);
}

// uses-cert: stamp GOLD F9B8-A435-D69B-ED60
TEST(GroupHealthSection, AFailedOrEmptyPartIsNullAndTheOthersStay)
{
    EXPECT_EQ(valueOf(samplePair(std::nullopt)), boot_test::kFirstNullObject);
    EXPECT_EQ(valueOf(samplePair("")), boot_test::kFirstNullObject);
}

// uses-cert: stamp GOLD 7976-158A-8725-D254
TEST(GroupHealthSection, APlannedPartOverItsQuotaIsNull)
{
    const std::string fits = textOfBytes(boot_test::kPlaybackValueBytes);
    EXPECT_EQ(valueOf({FakePart("playback", fits)}),
              "{\"playback\":" + fits + "}");
    const std::string over = textOfBytes(boot_test::kPlaybackValueBytes + 1);
    EXPECT_EQ(valueOf({FakePart("playback", over)}), "{\"playback\":null}");
}

// uses-cert: stamp GOLD 89C9-C748-6C30-1552
TEST(GroupHealthSection, SevenPartsAtTheirShareFitInOneSection)
{
    const std::string most = textOfBytes(boot_test::kSevenPartsValueBytes);
    const auto text = valueOf(plainParts(boot::kMaxHealthParts, most));
    EXPECT_LE(text.size(), boot::kMaxHealthSectionBytes);
    EXPECT_TRUE(api::JsonReader::parse(std::string_view(text))) << text;
    EXPECT_EQ(text.find(boot::kJsonNull), std::string::npos);
}

// uses-cert: stamp GOLD 27F0-404A-0F80-892F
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

// uses-cert: stamp GOLD 3876-4E51-5E90-C718
TEST(GroupHealthSection, ThePlannedServicesGroupFitsAtFullQuotas)
{
    const auto text = valueOf(sizedParts(boot_test::kServicesNames,
                                         boot_test::kServicesValueBytes));
    EXPECT_LE(text.size(), boot::kMaxHealthSectionBytes);
    EXPECT_TRUE(api::JsonReader::parse(std::string_view(text))) << text;
    EXPECT_EQ(text.find(boot::kJsonNull), std::string::npos);
}

// uses-cert: stamp GOLD C579-CB2B-9719-E122
TEST(GroupHealthSection, ThePlannedAudioGroupFitsAtFullQuotas)
{
    const auto text = valueOf(
        sizedParts(boot_test::kAudioNames, boot_test::kAudioValueBytes));
    EXPECT_LE(text.size(), boot::kMaxHealthSectionBytes);
    EXPECT_TRUE(api::JsonReader::parse(std::string_view(text))) << text;
    EXPECT_EQ(text.find(boot::kJsonNull), std::string::npos);
}
