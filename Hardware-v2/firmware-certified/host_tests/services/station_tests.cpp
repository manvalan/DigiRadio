// uses-cert: stamp-file GOLD 4F29-50BA-3D50-BA4E
/// @file
/// Tests of the station value and of its small parts.
#include <gtest/gtest.h>

#include "station_test_constants.hpp"
#include "svc/station.hpp"

namespace {

using svc::PresetSlot;
using svc::StationError;

}  // namespace

/// A preset slot exists only from 1 to 20.
// uses-cert: stamp GOLD 848B-39B9-24F7-2BA3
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
