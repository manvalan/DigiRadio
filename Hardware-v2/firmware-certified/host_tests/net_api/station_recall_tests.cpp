// uses-cert: stamp-file GOLD C477-A686-2222-E5E8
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
// uses-cert: stamp GOLD 00EC-70D0-50D4-7B84
void expectOnlyTuned(const svc::DabTarget &target)
{
    const auto recall = api::recallOf(target);

    EXPECT_EQ(recall.tune.band, api::TunerBand::Dab);
    EXPECT_FALSE(recall.play.has_value());
}

}  // namespace

// uses-cert: stamp GOLD 643F-39B6-3D5C-22DC
TEST(StationRecall, AnFmTargetIsTunedByFrequency)
{
    const auto recall = api::recallOf(
        svc::TuneTarget{core::Frequency<core::kHz>{kJazzKhz}});

    EXPECT_EQ(recall.tune.band, api::TunerBand::Fm);
    EXPECT_EQ(recall.tune.frequencyKhz, kJazzKhz);
    EXPECT_FALSE(recall.tune.antCap.has_value());
    EXPECT_FALSE(recall.play.has_value());
}

// uses-cert: stamp GOLD BF92-D397-378A-BA88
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

// uses-cert: stamp GOLD 380F-FE8C-0CB2-C2CE
TEST(StationRecall, ADabTargetWithoutBothIdsIsOnlyTuned)
{
    expectOnlyTuned({channelOf(kBbcIndex), std::nullopt, std::nullopt});
    expectOnlyTuned({channelOf(kBbcIndex), kBbcService, std::nullopt});
    expectOnlyTuned({channelOf(kBbcIndex), std::nullopt, kBbcComponent});
}
