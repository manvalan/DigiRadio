// uses-cert: stamp-file GOLD E040-EC9F-D1A4-450A
/// @file
/// The translation of a saved target into tuner requests.

#include <gtest/gtest.h>

#include "api/station_recall.hpp"
#include "api_station_test_constants.hpp"

namespace {

using api_test::kBbcComponent;
using api_test::kBbcIndex;
using api_test::kBbcService;
using api_test::kJazzKhz;

/// A DAB target that names no programme completely is only tuned.
// uses-cert: stamp GOLD 00EC-70D0-50D4-7B84
void expectOnlyTuned(const svc::DabTarget &target)
{
    const auto recall = api::recallOf(target);

    EXPECT_EQ(recall.tune.band, api::TunerBand::Dab);
    EXPECT_FALSE(recall.play.has_value());
}

}  // namespace

// uses-cert: stamp GOLD 5438-BA05-A2D5-1058
TEST(StationRecall, AnFmTargetIsTunedByFrequency)
{
    const auto recall = api::recallOf(svc::TuneTarget{kJazzKhz});

    EXPECT_EQ(recall.tune.band, api::TunerBand::Fm);
    EXPECT_EQ(recall.tune.frequencyKhz, kJazzKhz);
    EXPECT_FALSE(recall.tune.antCap.has_value());
    EXPECT_FALSE(recall.play.has_value());
}

// uses-cert: stamp GOLD F8F1-8302-8B49-04E2
TEST(StationRecall, ADabTargetWithIdsIsTunedAndPlayed)
{
    const auto recall = api::recallOf(
        svc::DabTarget{kBbcIndex, kBbcService, kBbcComponent});

    EXPECT_EQ(recall.tune.band, api::TunerBand::Dab);
    EXPECT_EQ(recall.tune.freqIndex, kBbcIndex);
    ASSERT_TRUE(recall.play.has_value());
    EXPECT_EQ(recall.play->serviceId, kBbcService);
    EXPECT_EQ(recall.play->componentId, kBbcComponent);
}

// uses-cert: stamp GOLD 39BB-4937-0DA7-0745
TEST(StationRecall, ADabTargetWithoutBothIdsIsOnlyTuned)
{
    expectOnlyTuned({kBbcIndex, std::nullopt, std::nullopt});
    expectOnlyTuned({kBbcIndex, kBbcService, std::nullopt});
    expectOnlyTuned({kBbcIndex, std::nullopt, kBbcComponent});
}
