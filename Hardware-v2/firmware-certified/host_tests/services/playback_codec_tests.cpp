// uses-cert: stamp-file GOLD 3CAB-DF70-7234-041F
/// @file
/// Tests of the stored form of the playback state.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "ble_maint/crc32.hpp"
#include "playback_test_constants.hpp"
#include "svc/playback_codec.hpp"
#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"

namespace {

// uses-cert: stamp GOLD 9A54-C48F-44CB-431E
svc::PlaybackState sampleState()
{
    return *svc::PlaybackState::create(svc_test::kStationIndex,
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

// uses-cert: stamp GOLD 92F6-397D-32F0-913B
TEST(PlaybackCodec, TruncatedBytesAreCorrupt)
{
    std::vector<std::uint8_t> bytes =
        svc::PlaybackCodec::encode(sampleState());
    bytes.pop_back();
    for (const auto& input : {bytes, std::vector<std::uint8_t>{}}) {
        const auto decoded = svc::PlaybackCodec::decode(input);
        ASSERT_FALSE(decoded.has_value());
        EXPECT_EQ(decoded.error(), svc::PlaybackError::Corrupt);
    }
}

// uses-cert: stamp GOLD 4CF5-A1CE-107E-1B57
TEST(PlaybackCodec, AnotherVersionIsUnknown)
{
    std::vector<std::uint8_t> bytes =
        svc::PlaybackCodec::encode(sampleState());
    bytes[svc::kPlaybackVersionOffset] = svc_test::kUnknownVersion;
    const auto decoded = svc::PlaybackCodec::decode(bytes);
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackError::UnknownVersion);
}

// uses-cert: stamp GOLD D185-FBAA-0427-7907
TEST(PlaybackCodec, AChangedByteFailsTheChecksum)
{
    std::vector<std::uint8_t> bytes =
        svc::PlaybackCodec::encode(sampleState());
    bytes.back() ^= 1;
    const auto decoded = svc::PlaybackCodec::decode(bytes);
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackError::Corrupt);
}

// uses-cert: stamp GOLD A74A-CF6F-0E98-B3DE
TEST(PlaybackCodec, ASourceOutsideTheEnumIsCorrupt)
{
    const auto decoded = svc::PlaybackCodec::decode(sampleWith(
        svc::kPlaybackSourceOffset, svc_test::kUnknownSourceByte));
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackError::Corrupt);
}

// uses-cert: stamp GOLD 2BA5-7DCD-A64C-0A85
TEST(PlaybackCodec, AnUnknownStationFlagIsCorrupt)
{
    const auto decoded = svc::PlaybackCodec::decode(sampleWith(
        svc::kPlaybackHasStationOffset, svc_test::kBadStationFlag));
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackError::Corrupt);
}

// uses-cert: stamp GOLD 377C-CFA7-0A4C-7DB5
TEST(PlaybackCodec, AVolumeOutsideTheRangeIsRefused)
{
    const auto decoded = svc::PlaybackCodec::decode(sampleWith(
        svc::kPlaybackVolumeOffset, svc_test::kTooLowVolumeByte));
    ASSERT_FALSE(decoded.has_value());
    EXPECT_EQ(decoded.error(), svc::PlaybackError::OutOfRange);
}

}  // namespace
