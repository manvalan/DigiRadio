// uses-cert: stamp-file GOLD 06A2-C6AD-C7B2-123C
/// @file
/// Tests of the stored form of the playback state.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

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

}  // namespace
