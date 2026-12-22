// uses-cert: stamp-file GOLD F0FE-C3F6-38B0-8B07
/// @file
/// Tests of the playback state value.

#include <gtest/gtest.h>

#include <optional>

#include "typed_values.hpp"
#include "playback_test_constants.hpp"
#include "station_test_constants.hpp"
#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"

namespace {

using svc_test::channelOf;

// uses-cert: stamp GOLD 4C92-E38C-D88A-D91C
TEST(PlaybackState, CreateKeepsTheFields)
{
    const auto state = svc::PlaybackState::create(
        svc_test::kStationKhz, svc_test::kQuietVolumeDb,
        svc::AudioSource::Dab);
    ASSERT_TRUE(state.has_value());
    EXPECT_EQ(state->lastStation(),
              svc::TuneTarget{svc_test::kStationKhz});
    EXPECT_EQ(state->volume(), svc_test::kQuietVolumeDb);
    EXPECT_EQ(state->source(), svc::AudioSource::Dab);
}

// uses-cert: stamp GOLD E81F-3224-67BB-E647
TEST(PlaybackState, EveryVolumeOfTheRadioIsKept)
{
    EXPECT_FALSE(core::VolumeLevel::make(svc_test::kBelowRangeVolume));
    EXPECT_FALSE(core::VolumeLevel::make(svc_test::kAboveRangeVolume));
    for (const auto volume :
         {svc_test::kTenthsVolume, svc_test::kAboveZeroVolume,
          svc_test::kLoudestVolume}) {
        const auto state = svc::PlaybackState::create(
            std::nullopt, volume, svc::AudioSource::Fm);
        ASSERT_TRUE(state.has_value());
        EXPECT_EQ(state->volume(), volume);
    }
}

// uses-cert: stamp GOLD EFC0-0EDF-640D-4541
TEST(PlaybackState, ATargetNoStationCouldHaveIsRefused)
{
    for (const svc::TuneTarget& target :
         {svc::TuneTarget{station_test::kFmOffRasterKhz},
          svc::TuneTarget{station_test::kFmAboveBandKhz}}) {
        const auto state = svc::PlaybackState::create(
            target, svc_test::kQuietVolumeDb, svc::AudioSource::Fm);
        ASSERT_FALSE(state.has_value());
        EXPECT_EQ(state.error(), svc::PlaybackDecodeError::OutOfRange);
    }
}

// uses-cert: stamp GOLD 99A6-8A93-746B-05D3
TEST(PlaybackState, DefaultsAreFmNoStationAndStartupVolume)
{
    const svc::PlaybackState state = svc::PlaybackState::defaults();
    EXPECT_FALSE(state.lastStation().has_value());
    EXPECT_EQ(state.source(), svc::AudioSource::Fm);
    EXPECT_EQ(state.volume(), svc::kDefaultVolume);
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
