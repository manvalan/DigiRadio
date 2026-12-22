// uses-cert: stamp-file GOLD 5545-D349-C135-3B8B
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
// uses-cert: stamp GOLD 2E86-A87A-46A8-F2BA
class StationRecallerTest : public ::testing::Test {
protected:
    api_test::FakeTunerControl tuner;
    api_test::FakeStoredAudioProfile profile;
    api_test::FakeLastStation last;
    api::StationRecaller recaller{tuner, profile, last};

    /// The failure a recall of the DAB station ends with.
    // uses-cert: stamp GOLD E832-4FBC-F162-FC60
    RecallFailure failureOfBbc()
    {
        const auto done = recaller.recall(api_test::bbcStation());
        EXPECT_FALSE(done.has_value());
        return done ? RecallFailure{RecallStep::Tune, PortFailure{}}
                    : done.error();
    }

    /// Neither the profile nor the last station was asked.
    // uses-cert: stamp GOLD BDCD-248F-FDCF-6836
    void expectNothingKept() const
    {
        EXPECT_EQ(profile.reapplications, 0U);
        EXPECT_TRUE(last.remembered.empty());
    }
};

// uses-cert: stamp GOLD F0B7-BDAD-AFC3-5A3A
TEST_F(StationRecallerTest, AnFmStationIsOneTune)
{
    EXPECT_TRUE(recaller.recall(api_test::jazzStation()).has_value());

    ASSERT_TRUE(tuner.calls.tune.has_value());
    EXPECT_EQ(tuner.calls.tune->frequencyKhz, api_test::kJazzKhz);
    EXPECT_EQ(tuner.calls.mutations, 1U);
}

// uses-cert: stamp GOLD C55A-1F7F-66E5-C6B4
TEST_F(StationRecallerTest, ADabStationIsTunedThenPlayed)
{
    EXPECT_TRUE(recaller.recall(api_test::bbcStation()).has_value());

    ASSERT_TRUE(tuner.calls.play.has_value());
    EXPECT_EQ(tuner.calls.play->serviceId, api_test::kBbcService);
    EXPECT_EQ(tuner.calls.mutations, 2U);
}

// uses-cert: stamp GOLD D934-FC33-4314-39AA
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

// uses-cert: stamp GOLD A967-2F09-8AEE-8FD5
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

// uses-cert: stamp GOLD 3CB0-F08C-BC7C-A95A
TEST_F(StationRecallerTest, ASuccessRemembersTheTargetOnce)
{
    const auto station = api_test::jazzStation();

    EXPECT_TRUE(recaller.recall(station).has_value());

    ASSERT_EQ(last.remembered.size(), 1U);
    EXPECT_EQ(last.remembered.front(), station.tuneTarget());
}

// uses-cert: stamp GOLD E15C-4FF5-0C8A-37AD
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

// uses-cert: stamp GOLD 3C57-1B9D-2DE0-3D3E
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

// uses-cert: stamp GOLD F84E-3877-7688-D388
TEST_F(StationRecallerTest, AFailedProfileRemembersNothing)
{
    for (const PortFailure failure : api_test::kAllFailures) {
        profile.failure = failure;
        EXPECT_EQ(failureOfBbc(),
                  (RecallFailure{RecallStep::Reapply, failure}));
    }
    EXPECT_TRUE(last.remembered.empty());
}

// uses-cert: stamp GOLD 345C-791C-EBB1-F7EB
TEST_F(StationRecallerTest, AFailedMemoryIsReported)
{
    last.failure = svc::PlaybackError::OutOfRange;

    EXPECT_EQ(failureOfBbc(),
              (RecallFailure{RecallStep::Remember,
                             svc::PlaybackError::OutOfRange}));
    EXPECT_EQ(last.remembered.size(), 1U);
}

}  // namespace
