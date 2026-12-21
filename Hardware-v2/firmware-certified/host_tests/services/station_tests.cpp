// uses-cert: stamp-file GOLD CC79-8A76-0B85-8E7C
/// @file
/// Tests of the station value and of its small parts.
#include <gtest/gtest.h>

#include "station_test_constants.hpp"
#include "svc/station.hpp"

namespace {

using svc::PresetSlot;
using svc::StationError;
using svc::StationName;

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
