// uses-cert: stamp-file GOLD 9BF6-A818-0B9A-795E
/// @file
/// Tests of the station value and of its small parts.
#include <gtest/gtest.h>

#include "station_test_constants.hpp"
#include "svc/station.hpp"

namespace {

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
