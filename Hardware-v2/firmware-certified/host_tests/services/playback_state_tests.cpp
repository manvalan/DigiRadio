// uses-cert: stamp-file GOLD 1C1A-9C62-FA84-154B
/// @file
/// Tests of the playback state value.

#include <gtest/gtest.h>

#include <optional>

#include "playback_test_constants.hpp"
#include "station_test_constants.hpp"
#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"

namespace {

// uses-cert: stamp GOLD 1A25-0A26-F10D-453E
TEST(PlaybackState, CreateKeepsTheFields)
{
    const auto state = svc::PlaybackState::create(
        svc_test::kStationKhz, svc_test::kQuietVolumeDb,
        svc::AudioSource::Dab);
    ASSERT_TRUE(state.has_value());
    EXPECT_EQ(state->lastStation(),
              svc::TuneTarget{svc_test::kStationKhz});
    EXPECT_EQ(state->volumeDb(), svc_test::kQuietVolumeDb);
    EXPECT_EQ(state->source(), svc::AudioSource::Dab);
}

// uses-cert: stamp GOLD 89FB-EA7E-DB33-65C6
TEST(PlaybackState, VolumeOutsideTheRangeIsRefused)
{
    for (const int volume :
         {svc::kVolumeMinDb - 1, svc::kVolumeMaxDb + 1}) {
        const auto state = svc::PlaybackState::create(
            std::nullopt, volume, svc::AudioSource::Fm);
        ASSERT_FALSE(state.has_value());
        EXPECT_EQ(state.error(), svc::PlaybackDecodeError::OutOfRange);
    }
}

// uses-cert: stamp GOLD 95DD-63C8-6602-DD4A
TEST(PlaybackState, ATargetNoStationCouldHaveIsRefused)
{
    for (const svc::TuneTarget& target :
         {svc::TuneTarget{station_test::kFmOffRasterKhz},
          svc::TuneTarget{
              svc::DabTarget{station_test::kDabIndexAboveRange}}}) {
        const auto state = svc::PlaybackState::create(
            target, svc_test::kQuietVolumeDb, svc::AudioSource::Fm);
        ASSERT_FALSE(state.has_value());
        EXPECT_EQ(state.error(), svc::PlaybackDecodeError::OutOfRange);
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
