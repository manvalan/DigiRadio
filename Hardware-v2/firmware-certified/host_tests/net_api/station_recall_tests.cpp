// uses-cert: stamp-file GOLD 5021-8678-816C-AA3D
/// @file
/// The translation of a saved target into tuner requests.

#include <gtest/gtest.h>

#include "../services/typed_values.hpp"
#include "api/station_recall.hpp"
#include "api_station_test_constants.hpp"

namespace {

using svc_test::channelOf;

using api_test::kBbcComponent;
using api_test::kBbcIndex;
using api_test::kBbcService;
using api_test::kJazzKhz;

/// A DAB target that names no programme completely is only tuned.
// uses-cert: stamp GOLD 8B00-2527-974C-AE16
void expectOnlyTuned(const svc::DabTarget &target)
{
    const auto recall = api::recallOf(target);

    EXPECT_EQ(recall.tune.band, api::TunerBand::Dab);
    EXPECT_FALSE(recall.play.has_value());
}

}  // namespace

// uses-cert: stamp GOLD 8BE7-C815-11B4-432E
TEST(StationRecall, AnFmTargetIsTunedByFrequency)
{
    const auto recall = api::recallOf(
        svc::TuneTarget{core::Frequency<core::kHz>{kJazzKhz}});

    EXPECT_EQ(recall.tune.band, api::TunerBand::Fm);
    EXPECT_EQ(recall.tune.frequencyKhz, kJazzKhz);
    EXPECT_EQ(recall.tune.antenna, api::AntennaChoice::automatic());
    EXPECT_FALSE(recall.play.has_value());
}

// uses-cert: stamp GOLD 5427-B447-BFD1-2D99
TEST(StationRecall, ADabTargetWithIdsIsTunedAndPlayed)
{
    const auto recall = api::recallOf(
        svc::DabTarget{channelOf(kBbcIndex), kBbcService,
                       kBbcComponent});

    EXPECT_EQ(recall.tune.band, api::TunerBand::Dab);
    EXPECT_EQ(recall.tune.freqIndex, kBbcIndex);
    ASSERT_TRUE(recall.play.has_value());
    EXPECT_EQ(recall.play->serviceId, kBbcService);
    EXPECT_EQ(recall.play->componentId, kBbcComponent);
}

// uses-cert: stamp GOLD B0CA-9CD2-07D0-77FE
TEST(StationRecall, ADabTargetWithoutBothIdsIsOnlyTuned)
{
    expectOnlyTuned({channelOf(kBbcIndex), std::nullopt, std::nullopt});
    expectOnlyTuned({channelOf(kBbcIndex), kBbcService, std::nullopt});
    expectOnlyTuned({channelOf(kBbcIndex), std::nullopt, kBbcComponent});
}
