// uses-cert: stamp-file GOLD 4BF7-B416-92AA-EC20
/// @file
/// The sequence of a recall over fake ports.

#include <cstddef>

#include <gtest/gtest.h>

#include "api/station_recaller.hpp"
#include "endpoint_test_support.hpp"
#include "fake_last_station.hpp"
#include "fake_stored_audio_profile.hpp"
#include "fake_tuner_control.hpp"
#include "station_test_values.hpp"

namespace {

using api::PortFailure;
using api::RecallFailure;
using api::RecallStep;

/// The fake ports and the recaller over them.
// uses-cert: stamp GOLD 4382-BF65-F9B0-1877
class StationRecallerTest : public ::testing::Test {
protected:
    api_test::FakeTunerControl tuner;
    api_test::FakeStoredAudioProfile profile;
    api_test::FakeLastStation last;
    api::StationRecaller recaller{tuner, profile, last};

    /// The failure a recall of the DAB station ends with.
    // uses-cert: stamp GOLD 8901-F588-07D7-967A
    RecallFailure failureOfBbc()
    {
        const auto done = recaller.recall(api_test::bbcStation());
        EXPECT_FALSE(done.has_value());
        return done ? RecallFailure{RecallStep::Tune, PortFailure{}}
                    : done.error();
    }

    /// Neither the profile nor the last station was asked.
    // uses-cert: stamp GOLD 2CF3-6A0D-3F10-873C
    void expectNothingKept() const
    {
        EXPECT_EQ(profile.reapplications, 0U);
        EXPECT_TRUE(last.remembered.empty());
    }
};

// uses-cert: stamp GOLD EE74-5694-878A-6C4E
TEST_F(StationRecallerTest, AnFmStationIsOneTune)
{
    EXPECT_TRUE(recaller.recall(api_test::jazzStation()).has_value());

    ASSERT_TRUE(tuner.calls.tune.has_value());
    EXPECT_EQ(tuner.calls.tune->frequencyKhz, api_test::kJazzKhz);
    EXPECT_EQ(tuner.calls.mutations, 1U);
}

// uses-cert: stamp GOLD CF13-BFA2-AD0A-33A1
TEST_F(StationRecallerTest, ADabStationIsTunedThenPlayed)
{
    EXPECT_TRUE(recaller.recall(api_test::bbcStation()).has_value());

    ASSERT_TRUE(tuner.calls.play.has_value());
    EXPECT_EQ(tuner.calls.play->serviceId, api_test::kBbcService);
    EXPECT_EQ(tuner.calls.mutations, 2U);
}

// uses-cert: stamp GOLD 41F3-C673-3B1D-3687
TEST_F(StationRecallerTest, ADabStationWithoutItsComponentIsOnlyTuned)
{
    const auto station = *svc::Station::dab(
        {api_test::channelOf(api_test::kBbcIndex), api_test::kBbcService,
            std::nullopt},
        *svc::StationName::make("Mux"));

    EXPECT_TRUE(recaller.recall(station).has_value());
    EXPECT_EQ(tuner.calls.mutations, 1U);
    EXPECT_FALSE(tuner.calls.play.has_value());
}

// uses-cert: stamp GOLD C7FF-D2D8-93CB-A33F
TEST_F(StationRecallerTest, TuneThenPlayThenProfileThenLastStation)
{
    std::size_t tunerCallsAtReapply = 0;
    std::size_t reapplicationsAtRemember = 0;
    profile.onCall = [&] { tunerCallsAtReapply = tuner.calls.mutations; };
    last.onCall = [&] { reapplicationsAtRemember = profile.reapplications; };

    EXPECT_TRUE(recaller.recall(api_test::bbcStation()).has_value());

    EXPECT_EQ(tunerCallsAtReapply, 2U);
    EXPECT_EQ(reapplicationsAtRemember, 1U);
}

// uses-cert: stamp GOLD 36CF-1F03-B40A-51F1
TEST_F(StationRecallerTest, ASuccessRemembersTheTargetOnce)
{
    const auto station = api_test::jazzStation();

    EXPECT_TRUE(recaller.recall(station).has_value());

    ASSERT_EQ(last.remembered.size(), 1U);
    EXPECT_EQ(last.remembered.front(), station.tuneTarget());
}

// uses-cert: stamp GOLD C2A0-56AC-CB92-3155
TEST_F(StationRecallerTest, AFailedTuneStopsThere)
{
    for (const PortFailure failure : api_test::kAllFailures) {
        tuner.failure = failure;
        EXPECT_EQ(failureOfBbc(),
                  (RecallFailure{RecallStep::Tune, failure}));
    }
    EXPECT_FALSE(tuner.calls.play.has_value());
    expectNothingKept();
}

// uses-cert: stamp GOLD BF1D-0B90-38AD-6208
TEST_F(StationRecallerTest, AFailedPlayStopsThere)
{
    for (const PortFailure failure : api_test::kAllFailures) {
        tuner.playFailure = failure;
        EXPECT_EQ(failureOfBbc(),
                  (RecallFailure{RecallStep::Play, failure}));
    }
    EXPECT_TRUE(tuner.calls.play.has_value());
    expectNothingKept();
}

// uses-cert: stamp GOLD 48E7-5E56-6ABA-FA76
TEST_F(StationRecallerTest, AFailedProfileRemembersNothing)
{
    for (const PortFailure failure : api_test::kAllFailures) {
        profile.failure = failure;
        EXPECT_EQ(failureOfBbc(),
                  (RecallFailure{RecallStep::Reapply, failure}));
    }
    EXPECT_TRUE(last.remembered.empty());
}

// uses-cert: stamp GOLD 55F5-1A83-9D5E-2A0B
TEST_F(StationRecallerTest, AFailedMemoryIsReported)
{
    last.failure = svc::PlaybackError::OutOfRange;

    EXPECT_EQ(failureOfBbc(),
              (RecallFailure{RecallStep::Remember,
                             svc::PlaybackError::OutOfRange}));
    EXPECT_EQ(last.remembered.size(), 1U);
}

}  // namespace
