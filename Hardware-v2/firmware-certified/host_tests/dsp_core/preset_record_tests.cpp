// uses-cert: stamp-file GOLD 4CA3-883C-73E1-FB05
/// @file
/// Host tests of the stored form of a user preset.

#include <algorithm>
#include <cstddef>

#include <gtest/gtest.h>

#include "dsp/preset_record.hpp"
#include "record_test_preset.hpp"
#include "record_test_support.hpp"

namespace {

using namespace record_test;
using dsp::PresetRecord;
using dsp::RecordError;

/// The record of the test preset.
// uses-cert: stamp GOLD 8787-64A8-A6E0-682A
Bytes stored()
{
    return PresetRecord::encode(testPreset());
}

/// Whether the record with that byte there is refused as damaged.
// uses-cert: stamp GOLD F4AD-783F-4DD6-302E
bool refusedWith(std::size_t at, std::uint8_t value)
{
    return isCorrupt<PresetRecord>(resealed(stored(), at, value));
}

/// Where a field of the changed band is.
// uses-cert: stamp GOLD 9AD7-A7A1-E906-4871
constexpr std::size_t inChangedBand(std::size_t field)
{
    return kBandsAt + kChangedStage * kBandBytes + field;
}

}  // namespace

// uses-cert: stamp GOLD EAB5-7408-22EB-ACF0
TEST(PresetRecord, TheBytesFollowTheDocumentedLayout)
{
    const Bytes bytes = stored();

    ASSERT_EQ(bytes.size(), kPresetRecordBytes);
    EXPECT_TRUE(std::ranges::equal(
        kPresetHead, std::span(bytes).first(kPresetHead.size())));
    EXPECT_TRUE(std::ranges::equal(
        kStoredBand, std::span(bytes).subspan(inChangedBand(0),
                                              kBandBytes)));
}

// uses-cert: stamp GOLD 87F9-7F0A-AF35-D976
TEST(PresetRecord, APresetComesBack)
{
    for (const auto name : {kShortName, kLongName}) {
        const auto preset = testPreset(name);
        const auto decoded =
            PresetRecord::decode(PresetRecord::encode(preset));
        ASSERT_TRUE(decoded.has_value() && decoded->has_value());
        EXPECT_EQ(**decoded, preset);
    }
}

// uses-cert: stamp GOLD 6E40-980A-6EDE-A446
TEST(PresetRecord, AnEmptyRecordHoldsNoPreset)
{
    const auto decoded = PresetRecord::decode(PresetRecord::empty());

    ASSERT_TRUE(decoded.has_value());
    EXPECT_FALSE(decoded->has_value());
}

// uses-cert: stamp GOLD 3214-323F-D7E9-E6AA
TEST(PresetRecord, DamageIsCorrupt)
{
    EXPECT_TRUE(refusesEveryDamage<PresetRecord>(stored()));
}

// uses-cert: stamp GOLD 8798-EBD4-E708-4F55
TEST(PresetRecord, ANameOfNoAllowedLengthIsCorrupt)
{
    for (const auto length : {kNoName, kTooLongNameLength}) {
        EXPECT_TRUE(refusedWith(kNameLengthAt, length));
    }
}

// uses-cert: stamp GOLD CB1E-9608-DA45-E5EA
TEST(PresetRecord, BytesAfterTheNameAreCorrupt)
{
    EXPECT_TRUE(refusedWith(kPaddingAt, kFlipMask));
}

// uses-cert: stamp GOLD AEAC-E4F8-5D06-8187
TEST(PresetRecord, ABandOutOfRangeIsCorrupt)
{
    for (const auto field : {kBandFrequencyHighAt, kBandQualityHighAt,
                             kBandGainHighAt}) {
        EXPECT_TRUE(refusedWith(inChangedBand(field), kFarHighByte));
    }
    EXPECT_TRUE(refusedWith(inChangedBand(kBandTypeAt),
                                   kUnknownBandType));
}

// uses-cert: stamp GOLD DE09-0FB6-B8BF-E7DC
TEST(PresetRecord, ANewerRecordSaysSo)
{
    const Bytes newer = resealed(stored(), dsp::kRecordVersionOffset,
                                 kNewerVersion);

    EXPECT_EQ(PresetRecord::decode(newer).error(),
              RecordError::NewerVersion);
}
