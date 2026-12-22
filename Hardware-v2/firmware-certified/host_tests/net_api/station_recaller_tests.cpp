// uses-cert: stamp-file GOLD 6328-6471-AB43-33DB
/// @file
/// The tuner sequence of a recall over a fake tuner.

#include <gtest/gtest.h>

#include "api/station_recaller.hpp"
#include "endpoint_test_support.hpp"
#include "fake_tuner_control.hpp"
#include "station_test_values.hpp"

namespace {

using api::PortFailure;
using api::RecallFailure;

/// The fake tuner and the recaller over it.
// uses-cert: stamp GOLD 93FF-2AF7-0ABC-359B
class StationRecallerTest : public ::testing::Test {
protected:
    api_test::FakeTunerControl tuner;
    api::StationRecaller recaller{tuner};

    /// The failure a recall of the DAB station ends with.
    // uses-cert: stamp GOLD DEC1-D4AD-59FD-68C8
    RecallFailure failureOfBbc()
    {
        const auto done = recaller.recall(api_test::bbcStation());
        EXPECT_FALSE(done.has_value());
        return done ? RecallFailure::TuneFailed : done.error();
    }
};

/// What a failure of the tuner is reported as.
// uses-cert: stamp GOLD C082-4811-27B7-58B5
RecallFailure reportedAs(PortFailure failure)
{
    return failure == PortFailure::StoreFailed ? RecallFailure::StoreFailed
                                               : RecallFailure::TuneFailed;
}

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

// uses-cert: stamp GOLD ACF4-F07E-65F8-5D59
TEST_F(StationRecallerTest, AFailedTunePlaysNothing)
{
    for (const PortFailure failure : api_test::kAllFailures) {
        tuner.failure = failure;
        EXPECT_EQ(failureOfBbc(), reportedAs(failure));
    }
    EXPECT_FALSE(tuner.calls.play.has_value());
}

// uses-cert: stamp GOLD 4E6E-47C4-499D-4FFA
TEST_F(StationRecallerTest, AFailedPlayIsReported)
{
    for (const PortFailure failure : api_test::kAllFailures) {
        tuner.playFailure = failure;
        EXPECT_EQ(failureOfBbc(), reportedAs(failure));
    }
    EXPECT_TRUE(tuner.calls.play.has_value());
}

}  // namespace
