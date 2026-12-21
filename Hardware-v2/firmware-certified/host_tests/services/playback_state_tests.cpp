// uses-cert: stamp-file GOLD 2522-D00A-2D2E-03D8
/// @file
/// Tests of the playback state value.

#include <gtest/gtest.h>

#include <optional>

#include "playback_test_constants.hpp"
#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"

namespace {

// uses-cert: stamp GOLD 04F2-DE34-434D-776C
TEST(PlaybackState, CreateKeepsTheFields)
{
    const auto state = svc::PlaybackState::create(
        svc_test::kStationIndex, svc_test::kQuietVolumeDb,
        svc::AudioSource::Dab);
    ASSERT_TRUE(state.has_value());
    EXPECT_EQ(state->lastStation(), svc_test::kStationIndex);
    EXPECT_EQ(state->volumeDb(), svc_test::kQuietVolumeDb);
    EXPECT_EQ(state->source(), svc::AudioSource::Dab);
}

// uses-cert: stamp GOLD 9154-2195-48CA-62C6
TEST(PlaybackState, VolumeOutsideTheRangeIsRefused)
{
    for (const int volume :
         {svc::kVolumeMinDb - 1, svc::kVolumeMaxDb + 1}) {
        const auto state = svc::PlaybackState::create(
            std::nullopt, volume, svc::AudioSource::Fm);
        ASSERT_FALSE(state.has_value());
        EXPECT_EQ(state.error(), svc::PlaybackError::OutOfRange);
    }
}

// uses-cert: stamp GOLD CE8B-8CEA-0664-A875
TEST(PlaybackState, DefaultsAreFmNoStationAndStartupVolume)
{
    const svc::PlaybackState state = svc::PlaybackState::defaults();
    EXPECT_FALSE(state.lastStation().has_value());
    EXPECT_EQ(state.source(), svc::AudioSource::Fm);
    EXPECT_EQ(state.volumeDb(), svc::kDefaultVolumeDb);
}

// uses-cert: stamp GOLD 998A-0E99-79A3-4F9F
TEST(PlaybackState, EqualWhenEveryFieldIsEqual)
{
    const svc::PlaybackState first = svc::PlaybackState::defaults();
    const auto other = svc::PlaybackState::create(
        std::nullopt, svc_test::kQuietVolumeDb, svc::AudioSource::Fm);
    ASSERT_TRUE(other.has_value());
    EXPECT_TRUE(first == svc::PlaybackState::defaults());
    EXPECT_FALSE(first == *other);
}

}  // namespace
