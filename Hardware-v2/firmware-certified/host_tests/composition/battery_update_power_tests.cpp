// uses-cert: stamp-file GOLD 5CF9-FA8C-5D2A-76BF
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
// uses-cert: stamp GOLD 88B4-4348-B62C-D900
UpdatePower powerWith(BatteryState state)
{
    power::BatteryLatch latch;
    latch.note(state);
    composition::BatteryUpdatePower source;
    source.attach(latch);
    return source.now();
}

// uses-cert: stamp GOLD 457B-CB43-95B2-8284
TEST(BatteryUpdatePower, EnoughBeforeTheLatchIsAttached)
{
    const composition::BatteryUpdatePower source;
    EXPECT_EQ(source.now(), UpdatePower::Enough);
}

// uses-cert: stamp GOLD C8EA-F136-88F0-9D9F
TEST(BatteryUpdatePower, TooLowOnALowOrCriticalBattery)
{
    EXPECT_EQ(powerWith(BatteryState::Low), UpdatePower::TooLow);
    EXPECT_EQ(powerWith(BatteryState::Critical), UpdatePower::TooLow);
}

// uses-cert: stamp GOLD 3BE7-FACC-3277-B8B0
TEST(BatteryUpdatePower, EnoughWithInputOrAnUnknownBattery)
{
    EXPECT_EQ(powerWith(BatteryState::Normal), UpdatePower::Enough);
    EXPECT_EQ(powerWith(BatteryState::Unknown), UpdatePower::Enough);
}

}  // namespace
