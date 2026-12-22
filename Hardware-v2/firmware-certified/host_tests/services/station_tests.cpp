// uses-cert: stamp-file GOLD D191-068A-DA85-2167
/// @file
/// Tests of the station value and of its small parts.
#include <gtest/gtest.h>

#include "typed_values.hpp"
#include "station_test_constants.hpp"
#include "svc/station.hpp"

namespace {

using svc_test::channelOf;

using svc::DabTarget;
using svc::PresetSlot;
using svc::Station;
using svc::StationError;
using svc::StationName;

/// Name that the tests know is valid.
// uses-cert: stamp GOLD 45A1-99C3-0A04-6B1D
StationName goodName()
{
    return *StationName::make(station_test::kName);
}

}  // namespace

/// A preset slot exists only from 1 to 20.
// uses-cert: stamp GOLD 694B-3564-D168-0DD8
TEST(PresetSlotTest, AcceptsOnlySlotsInRange)
{
    using namespace station_test;
    EXPECT_EQ(PresetSlot::make(kLowestSlot)->number(), kLowestSlot);
    EXPECT_EQ(PresetSlot::make(kHighestSlot)->number(), kHighestSlot);
    EXPECT_EQ(PresetSlot::make(kSlotBelowRange).error(),
              StationError::BadSlot);
    EXPECT_EQ(PresetSlot::make(kSlotAboveRange).error(),
              StationError::BadSlot);
}

/// A station name has from 1 to 32 bytes.
// uses-cert: stamp GOLD A535-2D1D-0FF5-B019
TEST(StationNameTest, AcceptsOnlyNamesThatFit)
{
    using namespace station_test;
    EXPECT_EQ(StationName::make(kName)->text(), kName);
    EXPECT_EQ(StationName::make(kLongestName)->text(), kLongestName);
    EXPECT_EQ(StationName::make("").error(), StationError::EmptyName);
    EXPECT_EQ(StationName::make(kTooLongName).error(),
              StationError::NameTooLong);
}

/// An FM station keeps its frequency, its name and its preset key.
// uses-cert: stamp GOLD C55B-E437-C020-FFE1
TEST(StationFmTest, KeepsFrequencyNameAndSlot)
{
    using namespace station_test;
    const auto slot = *PresetSlot::make(kLowestSlot);
    const auto station = Station::fm(kLowestFmKhz, goodName(), slot);
    ASSERT_TRUE(station.has_value());
    EXPECT_EQ(station->band(), radio::Band::Fm);
    EXPECT_EQ(station->fmFrequency(), kLowestFmKhz);
    EXPECT_EQ(station->name(), kName);
    EXPECT_EQ(station->presetSlot(), slot);
    EXPECT_EQ(Station::fm(kHighestFmKhz, goodName())->fmFrequency(),
              kHighestFmKhz);
}

/// A frequency outside the band or off the raster is refused.
// uses-cert: stamp GOLD 50E8-014A-3AFA-58C1
TEST(StationFmTest, RefusesFrequencyOutOfBandOrOffRaster)
{
    using namespace station_test;
    EXPECT_EQ(Station::fm(kFmBelowBandKhz, goodName()).error(),
              StationError::OutOfRange);
    EXPECT_EQ(Station::fm(kFmAboveBandKhz, goodName()).error(),
              StationError::OutOfRange);
    EXPECT_EQ(Station::fm(kFmOffRasterKhz, goodName()).error(),
              StationError::BadStep);
}

/// A DAB station keeps the ensemble and the service to play.
// uses-cert: stamp GOLD FA20-2D05-FDDA-6010
TEST(StationDabTest, KeepsItsTarget)
{
    using namespace station_test;
    const DabTarget target{channelOf(kDabIndex), kServiceId, kComponentId};
    const auto station = Station::dab(target, goodName());
    ASSERT_TRUE(station.has_value());
    EXPECT_EQ(station->band(), radio::Band::Dab);
    EXPECT_EQ(station->dabTarget(), target);
    EXPECT_FALSE(station->fmFrequency().has_value());
    EXPECT_FALSE(station->presetSlot().has_value());
}

/// The DAB table has the indices from 0 to 37.
// uses-cert: stamp GOLD BA5B-7BC8-C6E1-1545
TEST(StationDabTest, AcceptsOnlyIndicesOfTheTable)
{
    using namespace station_test;
    EXPECT_TRUE(
        Station::dab({channelOf(kLowestDabIndex)}, goodName()).has_value());
    EXPECT_TRUE(
        Station::dab({channelOf(kHighestDabIndex)}, goodName()).has_value());
    EXPECT_FALSE(
        radio::DabChannel::fromIndex(kDabIndexAboveRange).has_value());
}

/// The same frequency is the same station, whatever its name and key.
// uses-cert: stamp GOLD ABB0-475D-ABB9-E3C6
TEST(StationTargetTest, FmComparesTheFrequency)
{
    using namespace station_test;
    const auto low = *Station::fm(kLowestFmKhz, goodName());
    const auto lowWithKey = *Station::fm(
        kLowestFmKhz, *StationName::make(kLongestName),
        *PresetSlot::make(kLowestSlot));
    EXPECT_TRUE(low.sameTuneTarget(lowWithKey));
    EXPECT_FALSE(low.sameTuneTarget(
        *Station::fm(kHighestFmKhz, goodName())));
}

/// DAB compares index, service and component; FM is never DAB.
// uses-cert: stamp GOLD E1BA-7F95-14FC-1534
TEST(StationTargetTest, DabComparesIndexServiceAndComponent)
{
    using namespace station_test;
    const DabTarget target{channelOf(kDabIndex), kServiceId, kComponentId};
    const auto dab = *Station::dab(target, goodName());
    EXPECT_TRUE(dab.sameTuneTarget(*Station::dab(target, goodName())));
    EXPECT_FALSE(dab.sameTuneTarget(*Station::dab(
        {channelOf(kDabIndex), kOtherServiceId, kComponentId}, goodName())));
    EXPECT_FALSE(dab.sameTuneTarget(*Station::dab(
        {channelOf(kDabIndex), kServiceId, kOtherComponentId}, goodName())));
    EXPECT_FALSE(dab.sameTuneTarget(
        *Station::dab(
            {channelOf(kLowestDabIndex), kServiceId, kComponentId},
            goodName())));
    EXPECT_FALSE(dab.sameTuneTarget(
        *Station::fm(kLowestFmKhz, goodName())));
}

/// The tuning target of a station is its frequency or its DAB target.
// uses-cert: stamp GOLD 3FDB-354C-E128-A917
TEST(StationTuneTargetTest, TellsWhatToTune)
{
    using namespace station_test;
    const auto fm = Station::fm(kLowestFmKhz, goodName());
    EXPECT_EQ(fm->tuneTarget(), svc::TuneTarget{kLowestFmKhz});
    const DabTarget target{channelOf(kDabIndex), kServiceId, kComponentId};
    const auto dab = Station::dab(target, goodName());
    EXPECT_EQ(dab->tuneTarget(), svc::TuneTarget{target});
}

/// A tuning target is accepted only when a station could have it.
// uses-cert: stamp GOLD E5FA-A8E9-E3E0-9173
TEST(TuneTargetTest, IsCheckedByTheRulesOfAStation)
{
    using namespace station_test;
    EXPECT_TRUE(svc::checkTuneTarget(kLowestFmKhz).has_value());
    EXPECT_TRUE(
        svc::checkTuneTarget(DabTarget{channelOf(kHighestDabIndex)})
            .has_value());
    EXPECT_EQ(svc::checkTuneTarget(kFmAboveBandKhz).error(),
              StationError::OutOfRange);
    EXPECT_EQ(svc::checkTuneTarget(kFmOffRasterKhz).error(),
              StationError::BadStep);
}
