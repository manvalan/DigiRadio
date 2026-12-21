// uses-cert: stamp-file GOLD A87A-3E3A-199C-2F8E
/// @file
/// Tests of the station value and of its small parts.
#include <gtest/gtest.h>

#include "station_test_constants.hpp"
#include "svc/station.hpp"

namespace {

using svc::DabTarget;
using svc::PresetSlot;
using svc::Station;
using svc::StationError;
using svc::StationName;

/// Name that the tests know is valid.
// uses-cert: stamp GOLD E5D2-FC30-94C2-E9D1
StationName goodName()
{
    return *StationName::create(station_test::kName);
}

}  // namespace

/// A preset slot exists only from 1 to 20.
// uses-cert: stamp GOLD E0CF-D0AB-FB97-1239
TEST(PresetSlotTest, AcceptsOnlySlotsInRange)
{
    using namespace station_test;
    EXPECT_EQ(PresetSlot::create(kLowestSlot)->number(), kLowestSlot);
    EXPECT_EQ(PresetSlot::create(kHighestSlot)->number(), kHighestSlot);
    EXPECT_EQ(PresetSlot::create(kSlotBelowRange).error(),
              StationError::BadSlot);
    EXPECT_EQ(PresetSlot::create(kSlotAboveRange).error(),
              StationError::BadSlot);
}

/// A station name has from 1 to 32 bytes.
// uses-cert: stamp GOLD 043B-05C6-534A-6EDE
TEST(StationNameTest, AcceptsOnlyNamesThatFit)
{
    using namespace station_test;
    EXPECT_EQ(StationName::create(kName)->text(), kName);
    EXPECT_EQ(StationName::create(kLongestName)->text(), kLongestName);
    EXPECT_EQ(StationName::create("").error(), StationError::EmptyName);
    EXPECT_EQ(StationName::create(kTooLongName).error(),
              StationError::NameTooLong);
}

/// An FM station keeps its frequency, its name and its preset key.
// uses-cert: stamp GOLD 854D-D435-ACC4-F415
TEST(StationFmTest, KeepsFrequencyNameAndSlot)
{
    using namespace station_test;
    const auto slot = *PresetSlot::create(kLowestSlot);
    const auto station = Station::fm(kLowestFmKhz, goodName(), slot);
    ASSERT_TRUE(station.has_value());
    EXPECT_EQ(station->band(), svc::Band::Fm);
    EXPECT_EQ(station->fmKhz(), kLowestFmKhz);
    EXPECT_EQ(station->name(), kName);
    EXPECT_EQ(station->presetSlot(), slot);
    EXPECT_EQ(Station::fm(kHighestFmKhz, goodName())->fmKhz(),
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
// uses-cert: stamp GOLD F94D-0FA2-F8D0-AC0D
TEST(StationDabTest, KeepsItsTarget)
{
    using namespace station_test;
    const DabTarget target{kDabIndex, kServiceId, kComponentId};
    const auto station = Station::dab(target, goodName());
    ASSERT_TRUE(station.has_value());
    EXPECT_EQ(station->band(), svc::Band::Dab);
    EXPECT_EQ(station->dabTarget(), target);
    EXPECT_FALSE(station->fmKhz().has_value());
    EXPECT_FALSE(station->presetSlot().has_value());
}

/// The DAB table has the indices from 0 to 37.
// uses-cert: stamp GOLD B273-47DA-F6CC-E16A
TEST(StationDabTest, AcceptsOnlyIndicesOfTheTable)
{
    using namespace station_test;
    EXPECT_TRUE(Station::dab({kLowestDabIndex}, goodName()).has_value());
    EXPECT_TRUE(Station::dab({kHighestDabIndex}, goodName()).has_value());
    EXPECT_EQ(Station::dab({kDabIndexAboveRange}, goodName()).error(),
              StationError::OutOfRange);
}

/// The same frequency is the same station, whatever its name and key.
// uses-cert: stamp GOLD 3447-135D-CE45-44B9
TEST(StationTargetTest, FmComparesTheFrequency)
{
    using namespace station_test;
    const auto low = *Station::fm(kLowestFmKhz, goodName());
    const auto lowWithKey = *Station::fm(
        kLowestFmKhz, *StationName::create(kLongestName),
        *PresetSlot::create(kLowestSlot));
    EXPECT_TRUE(low.sameTuneTarget(lowWithKey));
    EXPECT_FALSE(low.sameTuneTarget(
        *Station::fm(kHighestFmKhz, goodName())));
}

/// DAB compares index, service and component; FM is never DAB.
// uses-cert: stamp GOLD CF5E-8E1A-00DA-1913
TEST(StationTargetTest, DabComparesIndexServiceAndComponent)
{
    using namespace station_test;
    const DabTarget target{kDabIndex, kServiceId, kComponentId};
    const auto dab = *Station::dab(target, goodName());
    EXPECT_TRUE(dab.sameTuneTarget(*Station::dab(target, goodName())));
    EXPECT_FALSE(dab.sameTuneTarget(*Station::dab(
        {kDabIndex, kOtherServiceId, kComponentId}, goodName())));
    EXPECT_FALSE(dab.sameTuneTarget(*Station::dab(
        {kDabIndex, kServiceId, kOtherComponentId}, goodName())));
    EXPECT_FALSE(dab.sameTuneTarget(
        *Station::dab({kLowestDabIndex, kServiceId, kComponentId},
                      goodName())));
    EXPECT_FALSE(dab.sameTuneTarget(
        *Station::fm(kLowestFmKhz, goodName())));
}

/// The tuning target of a station is its frequency or its DAB target.
// uses-cert: stamp GOLD 52D5-1B4C-6777-F3BF
TEST(StationTuneTargetTest, TellsWhatToTune)
{
    using namespace station_test;
    const auto fm = Station::fm(kLowestFmKhz, goodName());
    EXPECT_EQ(fm->tuneTarget(), svc::TuneTarget{kLowestFmKhz});
    const DabTarget target{kDabIndex, kServiceId, kComponentId};
    const auto dab = Station::dab(target, goodName());
    EXPECT_EQ(dab->tuneTarget(), svc::TuneTarget{target});
}

/// A tuning target is accepted only when a station could have it.
// uses-cert: stamp GOLD 53B6-410C-9621-7B6B
TEST(TuneTargetTest, IsCheckedByTheRulesOfAStation)
{
    using namespace station_test;
    EXPECT_TRUE(svc::checkTuneTarget(kLowestFmKhz).has_value());
    EXPECT_TRUE(svc::checkTuneTarget(DabTarget{kHighestDabIndex}).has_value());
    EXPECT_EQ(svc::checkTuneTarget(kFmAboveBandKhz).error(),
              StationError::OutOfRange);
    EXPECT_EQ(svc::checkTuneTarget(kFmOffRasterKhz).error(),
              StationError::BadStep);
    EXPECT_EQ(
        svc::checkTuneTarget(DabTarget{kDabIndexAboveRange}).error(),
        StationError::OutOfRange);
}
