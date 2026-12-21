// uses-cert: stamp-file GOLD BC0F-8AA8-17D1-DD69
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

// uses-cert: stamp GOLD 014F-D03E-5F2B-3ACF
TEST(PlaybackCodec, EncodeStartsWithTheVersionAndHasAFixedSize)
{
    const std::vector<std::uint8_t> bytes =
        svc::PlaybackCodec::encode(sampleState());
    ASSERT_EQ(bytes.size(), svc::kPlaybackStoredBytes);
    EXPECT_EQ(bytes[svc::kPlaybackVersionOffset], svc::kPlaybackFormatVersion);
}

}  // namespace
