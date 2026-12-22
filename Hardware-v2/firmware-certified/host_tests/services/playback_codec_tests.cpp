// uses-cert: stamp-file GOLD 2419-7B44-2264-289A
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

// uses-cert: stamp GOLD CD5F-DB52-EA74-2294
svc::PlaybackState sampleState()
{
    return *svc::PlaybackState::create(svc_test::kStationKhz,
                                       svc_test::kQuietVolumeDb,
                                       svc::AudioSource::Bluetooth);
}

/// The bytes with their CRC-32 written again.
// uses-cert: stamp GOLD A714-E6C3-39BA-D2CA
std::vector<std::uint8_t> resealed(std::vector<std::uint8_t> bytes)
{
    bytes.resize(bytes.size() - svc::kPlaybackChecksumBytes);
    core::appendU32Le(bytes, core::crc32(bytes));
    return bytes;
}

/// The bytes of the sample with one field replaced and the CRC redone.
// uses-cert: stamp GOLD 6F73-C2D1-C914-8B36
std::vector<std::uint8_t> sampleWith(std::size_t offset, std::uint8_t value)
{
    std::vector<std::uint8_t> bytes =
        svc::PlaybackCodec::encode(sampleState());
    bytes[offset] = value;
    return resealed(bytes);
}

// uses-cert: stamp GOLD C608-E0B1-F86A-1C22
TEST(PlaybackCodec, EncodeStartsWithTheVersionAndHasAFixedSize)
{
    const std::vector<std::uint8_t> bytes =
        svc::PlaybackCodec::encode(sampleState());
    ASSERT_EQ(bytes.size(), svc::kPlaybackStoredBytes);
    EXPECT_EQ(bytes[svc::kPlaybackVersionOffset], svc::kPlaybackFormatVersion);
}

// uses-cert: stamp GOLD D45D-5C3E-4AF2-6F1E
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

// uses-cert: stamp GOLD 77D1-FDA9-363C-88C4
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

// uses-cert: stamp GOLD E6E7-4C0E-8BD4-67DC
TEST(PlaybackCodec, AnotherVersionIsUnknown)
{
    std::vector<std::uint8_t> bytes =
        svc::PlaybackCodec::encode(sampleState());
    bytes[svc::kPlaybackVersionOffset] = svc_test::kUnknownVersion;
    const auto decoded = svc::PlaybackCodec::decode(bytes);
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::UnknownVersion);
}

// uses-cert: stamp GOLD 8B09-D458-6F33-1907
TEST(PlaybackCodec, AChangedByteFailsTheChecksum)
{
    std::vector<std::uint8_t> bytes =
        svc::PlaybackCodec::encode(sampleState());
    bytes.back() ^= 1;
    const auto decoded = svc::PlaybackCodec::decode(bytes);
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::Corrupt);
}

// uses-cert: stamp GOLD 1716-CAEE-DA5D-360E
TEST(PlaybackCodec, ASourceOutsideTheEnumIsCorrupt)
{
    const auto decoded = svc::PlaybackCodec::decode(sampleWith(
        svc::kPlaybackSourceOffset, svc_test::kUnknownSourceByte));
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::Corrupt);
}

// uses-cert: stamp GOLD 1EFD-D63D-F14F-C904
TEST(PlaybackCodec, AnUnknownStationFlagIsCorrupt)
{
    const auto decoded = svc::PlaybackCodec::decode(sampleWith(
        svc::kPlaybackHasStationOffset, svc_test::kBadStationFlag));
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::Corrupt);
}

/// The sample with those two volume bytes and the CRC redone.
// uses-cert: stamp GOLD 4793-BBF2-1A75-57E4
std::vector<std::uint8_t> withVolumeBytes(std::uint8_t low,
                                          std::uint8_t high)
{
    std::vector<std::uint8_t> bytes =
        sampleWith(svc::kPlaybackVolumeOffset, low);
    bytes[svc::kPlaybackVolumeOffset + 1] = high;
    return resealed(bytes);
}

// uses-cert: stamp GOLD A243-0301-8F01-2DA3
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
// uses-cert: stamp GOLD A286-1CE9-5FCB-3A92
svc::PlaybackState stateAt(core::VolumeLevel volume)
{
    return *svc::PlaybackState::create(std::nullopt, volume,
                                       svc::AudioSource::Fm);
}

// uses-cert: stamp GOLD 7E43-833C-38C6-107F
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

// uses-cert: stamp GOLD 035F-CBA3-D59E-3A3B
TEST(PlaybackCodec, TheLoudestVolumeSurvivesEncodeAndDecode)
{
    const auto decoded = svc::PlaybackCodec::decode(
        svc::PlaybackCodec::encode(stateAt(svc_test::kLoudestVolume)));
    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded->volume(), svc_test::kLoudestVolume);
}

/// The stored state of format 2 kept in the constants.
// uses-cert: stamp GOLD C4CF-32DC-2F6F-8AC8
std::vector<std::uint8_t> secondFormat()
{
    return {svc_test::kSecondFormatState.begin(),
            svc_test::kSecondFormatState.end()};
}

// uses-cert: stamp GOLD AC0C-30CB-5359-7ED0
TEST(PlaybackCodec, AStateOfTheSecondFormatIsRead)
{
    const auto decoded = svc::PlaybackCodec::decode(secondFormat());
    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded->volume(), svc_test::kSecondFormatVolume);
    EXPECT_EQ(decoded->source(), svc::AudioSource::Dab);
    EXPECT_EQ(decoded->lastStation(),
              svc::TuneTarget{svc_test::kStationKhz});
}

// uses-cert: stamp GOLD C695-DCC1-6C9B-87B6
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
// uses-cert: stamp GOLD A24B-9AC9-F7AF-8AAB
svc::PlaybackState stateOn(const svc::TuneTarget& target)
{
    return *svc::PlaybackState::create(target, svc_test::kQuietVolumeDb,
                                       svc::AudioSource::Dab);
}

// uses-cert: stamp GOLD 9A1E-EB03-C0B0-FD3B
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

// uses-cert: stamp GOLD 1B93-9684-414C-F5B3
TEST(PlaybackCodec, ATargetOutsideTheLimitsIsCorrupt)
{
    const std::size_t value =
        svc::kPlaybackTargetOffset + svc::kTargetValueOffset;
    const auto decoded = svc::PlaybackCodec::decode(sampleWith(value, 1));
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::Corrupt);
}

// uses-cert: stamp GOLD 9200-09B8-F7FC-DF28
TEST(PlaybackCodec, AServiceOnAnFmTargetIsCorrupt)
{
    const auto decoded = svc::PlaybackCodec::decode(sampleWith(
        svc::kPlaybackTargetOffset + svc::kTargetHasSidOffset, 1));
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::Corrupt);
}

/// The first format kept a position in the list: it is not migrated.
// uses-cert: stamp GOLD C34C-0343-489F-07EC
TEST(PlaybackCodec, TheFirstFormatIsUnknown)
{
    std::vector<std::uint8_t> bytes(svc_test::kFirstFormatBytes);
    bytes[svc::kPlaybackVersionOffset] = svc_test::kFirstFormatVersion;
    const auto decoded = svc::PlaybackCodec::decode(bytes);
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::UnknownVersion);
}

}  // namespace
