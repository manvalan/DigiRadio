// uses-cert: stamp-file GOLD 31C4-AB36-52FD-61AC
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

// uses-cert: stamp GOLD 611D-2358-F6B2-B3B4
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

// uses-cert: stamp GOLD CB21-7261-BA2A-6F78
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

// uses-cert: stamp GOLD 2F0E-56F0-F48D-0782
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

// uses-cert: stamp GOLD BC37-F65D-89F3-6A90
TEST(PlaybackState, DefaultsAreFmNoStationAndStartupVolume)
{
    const svc::PlaybackState state = svc::PlaybackState::defaults();
    EXPECT_FALSE(state.lastStation().has_value());
    EXPECT_EQ(state.source(), svc::AudioSource::Fm);
    EXPECT_EQ(state.volume(), svc::kDefaultVolume);
}

// uses-cert: stamp GOLD A8D4-ADC2-C211-402B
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
