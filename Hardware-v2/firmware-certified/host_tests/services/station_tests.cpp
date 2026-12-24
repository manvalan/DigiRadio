// uses-cert: stamp-file GOLD 6088-4D04-C006-7F10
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
// uses-cert: stamp GOLD 7BEB-8D5A-E751-817C
StationName goodName()
{
    return *StationName::make(station_test::kName);
}

}  // namespace

/// A preset slot exists only from 1 to 20.
// uses-cert: stamp GOLD 6777-63D9-45C3-58F2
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
// uses-cert: stamp GOLD E1CA-D01B-B848-9D8F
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
// uses-cert: stamp GOLD 07BB-ED6A-9B7B-8B8F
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
// uses-cert: stamp GOLD 180D-A8BB-7990-D1E9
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
// uses-cert: stamp GOLD 96CE-25B5-DD21-1BA8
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
// uses-cert: stamp GOLD 4A7D-1830-4E91-1AB7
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
// uses-cert: stamp GOLD 447E-1E67-D945-B980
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
// uses-cert: stamp GOLD FB52-59C9-F6AF-CAC8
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
// uses-cert: stamp GOLD F1B6-8BB3-BDDA-21E6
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
// uses-cert: stamp GOLD 870E-E322-7AB1-18F3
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
