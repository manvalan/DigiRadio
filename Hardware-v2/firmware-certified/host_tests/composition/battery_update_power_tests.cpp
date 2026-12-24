// uses-cert: stamp-file GOLD 90C8-3B10-146F-7C02
/// @file
/// Host tests of the power an update needs: refused on a low or critical
/// battery only.

#include <gtest/gtest.h>

#include "composition/battery_update_power.hpp"
#include "power/battery_state.hpp"

namespace {

using boot::UpdatePower;
using power::BatteryState;

/// What the source answers with the latch in the state.
// uses-cert: stamp GOLD BC7D-5025-D900-E05A
UpdatePower powerWith(BatteryState state)
{
    power::BatteryLatch latch;
    latch.note(state);
    composition::BatteryUpdatePower source;
    source.attach(latch);
    return source.now();
}

// uses-cert: stamp GOLD 3B79-52A0-116D-84FF
TEST(BatteryUpdatePower, EnoughBeforeTheLatchIsAttached)
{
    const composition::BatteryUpdatePower source;
    EXPECT_EQ(source.now(), UpdatePower::Enough);
}

// uses-cert: stamp GOLD 7599-6C8D-EE4E-7DBF
TEST(BatteryUpdatePower, TooLowOnALowOrCriticalBattery)
{
    EXPECT_EQ(powerWith(BatteryState::Low), UpdatePower::TooLow);
    EXPECT_EQ(powerWith(BatteryState::Critical), UpdatePower::TooLow);
}

// uses-cert: stamp GOLD EC58-C327-EF1C-9F2D
TEST(BatteryUpdatePower, EnoughWithInputOrAnUnknownBattery)
{
    EXPECT_EQ(powerWith(BatteryState::Normal), UpdatePower::Enough);
    EXPECT_EQ(powerWith(BatteryState::Unknown), UpdatePower::Enough);
}

}  // namespace
