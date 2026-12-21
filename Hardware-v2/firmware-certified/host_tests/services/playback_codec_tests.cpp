// uses-cert: stamp-file GOLD 749F-B724-D83C-9FEE
/// @file
/// Tests of the stored form of the playback state.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "typed_values.hpp"
#include "ble_maint/crc32.hpp"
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

/// The bytes of the sample with one field replaced and the CRC redone.
// uses-cert: stamp GOLD 9840-37B1-F03D-A2A7
std::vector<std::uint8_t> sampleWith(std::size_t offset, std::uint8_t value)
{
    std::vector<std::uint8_t> bytes =
        svc::PlaybackCodec::encode(sampleState());
    bytes.resize(svc::kPlaybackChecksumOffset);
    bytes[offset] = value;
    std::uint32_t crc = ble_maint::crc32(bytes);
    for (std::size_t i = 0; i < svc::kPlaybackChecksumBytes; ++i) {
        bytes.push_back(static_cast<std::uint8_t>(crc));
        crc >>= svc::kPlaybackByteBits;
    }
    return bytes;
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

// uses-cert: stamp GOLD 6485-BD6F-93A9-4E7A
TEST(PlaybackCodec, AVolumeOutsideTheRangeIsRefused)
{
    const auto decoded = svc::PlaybackCodec::decode(sampleWith(
        svc::kPlaybackVolumeOffset, svc_test::kTooLowVolumeByte));
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackDecodeError::OutOfRange);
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
