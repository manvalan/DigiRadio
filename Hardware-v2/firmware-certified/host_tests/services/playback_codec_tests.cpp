// uses-cert: stamp-file GOLD FEE2-DC1B-9B0F-E67E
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

}  // namespace
