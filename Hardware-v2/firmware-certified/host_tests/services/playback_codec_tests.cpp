// uses-cert: stamp-file GOLD CF33-2C15-277A-8462
/// @file
/// Tests of the stored form of the playback state.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "typed_values.hpp"
#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "playback_test_constants.hpp"
#include "station_test_constants.hpp"
#include "svc/playback_codec.hpp"
#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"

namespace {

using svc_test::channelOf;

// uses-cert: stamp GOLD 071E-C79C-5615-E87E
svc::PlaybackState sampleState()
{
    return *svc::PlaybackState::create(svc_test::kStationKhz,
                                       svc_test::kQuietVolumeDb,
                                       svc::AudioSource::Bluetooth);
}

/// The bytes with their CRC-32 written again.
// uses-cert: stamp GOLD 7734-3736-88BD-EDEC
std::vector<std::uint8_t> resealed(std::vector<std::uint8_t> bytes)
{
    bytes.resize(bytes.size() - svc::kPlaybackChecksumBytes);
    core::appendU32Le(bytes, core::crc32(bytes));
    return bytes;
}

/// The bytes of the sample with one field replaced and the CRC redone.
// uses-cert: stamp GOLD A60A-35BA-8D5C-5B77
std::vector<std::uint8_t> sampleWith(std::size_t offset, std::uint8_t value)
{
    std::vector<std::uint8_t> bytes =
        svc::PlaybackCodec::encode(sampleState());
    bytes[offset] = value;
    return resealed(bytes);
}

// uses-cert: stamp GOLD 34EB-7643-1E79-3D42
TEST(PlaybackCodec, EncodeStartsWithTheVersionAndHasAFixedSize)
{
    const std::vector<std::uint8_t> bytes =
        svc::PlaybackCodec::encode(sampleState());
    ASSERT_EQ(bytes.size(), svc::kPlaybackStoredBytes);
    EXPECT_EQ(bytes[svc::kPlaybackVersionOffset], svc::kPlaybackFormatVersion);
}

// uses-cert: stamp GOLD 56E2-C18B-2635-B896
TEST(PlaybackCodec, RoundTripKeepsTheState)
{
    const auto decoded = svc::PlaybackCodec::decode(
        svc::PlaybackCodec::encode(sampleState()));
    ASSERT_TRUE(decoded.has_value());
    EXPECT_TRUE(*decoded == sampleState());
    const auto plain = svc::PlaybackCodec::decode(
        svc::PlaybackCodec::encode(svc::PlaybackState::defaults()));
    ASSERT_TRUE(plain.has_value());
    EXPECT_TRUE(*plain == svc::PlaybackState::defaults());
}

// uses-cert: stamp GOLD 7B96-3EBA-5362-4F8E
TEST(PlaybackCodec, TruncatedBytesAreCorrupt)
{
    std::vector<std::uint8_t> bytes =
        svc::PlaybackCodec::encode(sampleState());
    bytes.pop_back();
    for (const auto& input : {bytes, std::vector<std::uint8_t>{}}) {
        const auto decoded = svc::PlaybackCodec::decode(input);
        ASSERT_FALSE(decoded.has_value());
        EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::Corrupt);
    }
}

// uses-cert: stamp GOLD B548-A85C-0192-EC93
TEST(PlaybackCodec, AnotherVersionIsUnknown)
{
    std::vector<std::uint8_t> bytes =
        svc::PlaybackCodec::encode(sampleState());
    bytes[svc::kPlaybackVersionOffset] = svc_test::kUnknownVersion;
    const auto decoded = svc::PlaybackCodec::decode(bytes);
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::UnknownVersion);
}

// uses-cert: stamp GOLD AAE4-9404-829B-F31F
TEST(PlaybackCodec, AChangedByteFailsTheChecksum)
{
    std::vector<std::uint8_t> bytes =
        svc::PlaybackCodec::encode(sampleState());
    bytes.back() ^= 1;
    const auto decoded = svc::PlaybackCodec::decode(bytes);
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::Corrupt);
}

// uses-cert: stamp GOLD 6006-E585-0A6C-1EDB
TEST(PlaybackCodec, ASourceOutsideTheEnumIsCorrupt)
{
    const auto decoded = svc::PlaybackCodec::decode(sampleWith(
        svc::kPlaybackSourceOffset, svc_test::kUnknownSourceByte));
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::Corrupt);
}

// uses-cert: stamp GOLD 7896-9034-A835-6FC2
TEST(PlaybackCodec, AnUnknownStationFlagIsCorrupt)
{
    const auto decoded = svc::PlaybackCodec::decode(sampleWith(
        svc::kPlaybackHasStationOffset, svc_test::kBadStationFlag));
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::Corrupt);
}

/// The sample with those two volume bytes and the CRC redone.
// uses-cert: stamp GOLD 4018-E912-503F-851C
std::vector<std::uint8_t> withVolumeBytes(std::uint8_t low,
                                          std::uint8_t high)
{
    std::vector<std::uint8_t> bytes =
        sampleWith(svc::kPlaybackVolumeOffset, low);
    bytes[svc::kPlaybackVolumeOffset + 1] = high;
    return resealed(bytes);
}

// uses-cert: stamp GOLD B9BA-27B0-ED73-3DCD
TEST(PlaybackCodec, AVolumeOutsideTheRangeIsRefused)
{
    for (const auto& bytes :
         {withVolumeBytes(svc_test::kTooLowVolumeLowByte,
                          svc_test::kTooLowVolumeHighByte),
          withVolumeBytes(svc_test::kTooLoudVolumeLowByte, 0)}) {
        const auto decoded = svc::PlaybackCodec::decode(bytes);
        ASSERT_FALSE(decoded.has_value());
        EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::OutOfRange);
    }
}

/// A state at that volume, on no station.
// uses-cert: stamp GOLD EC38-91C0-9E79-95FA
svc::PlaybackState stateAt(core::VolumeLevel volume)
{
    return *svc::PlaybackState::create(std::nullopt, volume,
                                       svc::AudioSource::Fm);
}

// uses-cert: stamp GOLD 94C8-FE1C-17BA-7581
TEST(PlaybackCodec, TenthsOfADecibelSurviveEncodeAndDecode)
{
    const auto bytes = svc::PlaybackCodec::encode(
        stateAt(svc_test::kTenthsVolume));
    ASSERT_EQ(bytes.size(), svc_test::kThirdFormatBytes);
    EXPECT_EQ(bytes[svc::kPlaybackVolumeOffset], svc_test::kTenthsLowByte);
    EXPECT_EQ(bytes[svc::kPlaybackVolumeOffset + 1],
              svc_test::kTenthsHighByte);
    const auto decoded = svc::PlaybackCodec::decode(bytes);
    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded->volume(), svc_test::kTenthsVolume);
}

// uses-cert: stamp GOLD EF45-C36A-2025-1C06
TEST(PlaybackCodec, TheLoudestVolumeSurvivesEncodeAndDecode)
{
    const auto decoded = svc::PlaybackCodec::decode(
        svc::PlaybackCodec::encode(stateAt(svc_test::kLoudestVolume)));
    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded->volume(), svc_test::kLoudestVolume);
}

/// The stored state of format 2 kept in the constants.
// uses-cert: stamp GOLD 5A20-085C-3437-20E5
std::vector<std::uint8_t> secondFormat()
{
    return {svc_test::kSecondFormatState.begin(),
            svc_test::kSecondFormatState.end()};
}

// uses-cert: stamp GOLD 0D43-2CBD-3377-5AC0
TEST(PlaybackCodec, AStateOfTheSecondFormatIsRead)
{
    const auto decoded = svc::PlaybackCodec::decode(secondFormat());
    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded->volume(), svc_test::kSecondFormatVolume);
    EXPECT_EQ(decoded->source(), svc::AudioSource::Dab);
    EXPECT_EQ(decoded->lastStation(),
              svc::TuneTarget{svc_test::kStationKhz});
}

// uses-cert: stamp GOLD EC0C-951D-FB23-826F
TEST(PlaybackCodec, ADamagedStateOfTheSecondFormatIsCorrupt)
{
    std::vector<std::uint8_t> flipped = secondFormat();
    flipped.back() ^= 1;
    std::vector<std::uint8_t> shorter = secondFormat();
    shorter.pop_back();
    for (const auto& bytes : {flipped, shorter}) {
        const auto decoded = svc::PlaybackCodec::decode(bytes);
        ASSERT_FALSE(decoded.has_value());
        EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::Corrupt);
    }
}

/// A state whose last station is that target.
// uses-cert: stamp GOLD 9E14-24AE-A944-AC49
svc::PlaybackState stateOn(const svc::TuneTarget& target)
{
    return *svc::PlaybackState::create(target, svc_test::kQuietVolumeDb,
                                       svc::AudioSource::Dab);
}

// uses-cert: stamp GOLD 3442-7C04-0530-CFFF
TEST(PlaybackCodec, RoundTripKeepsEveryKindOfTarget)
{
    using namespace station_test;
    for (const svc::TuneTarget& target :
         {svc::TuneTarget{kHighestFmKhz},
          svc::TuneTarget{svc::DabTarget{channelOf(kDabIndex), kServiceId,
                                         kComponentId}},
          svc::TuneTarget{
              svc::DabTarget{channelOf(kDabIndex), kServiceId}},
          svc::TuneTarget{svc::DabTarget{channelOf(kDabIndex), std::nullopt,
                                         kComponentId}},
          svc::TuneTarget{
              svc::DabTarget{channelOf(kHighestDabIndex)}}}) {
        const auto decoded = svc::PlaybackCodec::decode(
            svc::PlaybackCodec::encode(stateOn(target)));
        ASSERT_TRUE(decoded.has_value());
        EXPECT_EQ(decoded->lastStation(), target);
    }
}

// uses-cert: stamp GOLD 653C-8A8C-A176-501D
TEST(PlaybackCodec, ATargetOutsideTheLimitsIsCorrupt)
{
    const std::size_t value =
        svc::kPlaybackTargetOffset + svc::kTargetValueOffset;
    const auto decoded = svc::PlaybackCodec::decode(sampleWith(value, 1));
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::Corrupt);
}

// uses-cert: stamp GOLD D905-18A4-B304-BCAE
TEST(PlaybackCodec, AServiceOnAnFmTargetIsCorrupt)
{
    const auto decoded = svc::PlaybackCodec::decode(sampleWith(
        svc::kPlaybackTargetOffset + svc::kTargetHasSidOffset, 1));
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::Corrupt);
}

/// The first format kept a position in the list: it is not migrated.
// uses-cert: stamp GOLD 5D96-6DA2-3884-5093
TEST(PlaybackCodec, TheFirstFormatIsUnknown)
{
    std::vector<std::uint8_t> bytes(svc_test::kFirstFormatBytes);
    bytes[svc::kPlaybackVersionOffset] = svc_test::kFirstFormatVersion;
    const auto decoded = svc::PlaybackCodec::decode(bytes);
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::UnknownVersion);
}

}  // namespace
