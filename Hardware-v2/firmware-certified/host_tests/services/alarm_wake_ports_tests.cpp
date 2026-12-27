// uses-cert: stamp-file GOLD 501A-19B5-663C-999D
/// @file
/// Host tests of the fakes of the ports of the wake sequence: they build
/// behind the ports and note what was asked.

#include <gtest/gtest.h>

#include "fake_wake_ports.hpp"

namespace {

using alarm_test::Calls;

}  // namespace

/// The wake lifts the standby and nothing else; the alarm never does it.
// uses-cert: stamp GOLD 4416-6005-2588-9431
TEST(AlarmWakePorts, TheWakeLiftsTheStandbyOfTheFake)
{
    Calls log;
    alarm_test::FakeWakeSound sound;
    alarm_test::FakeWakeOutput output{log, sound};
    sound.held.insert(svc::WakeHold::Standby);
    svc::IAlarmWake& wake = output;
    ASSERT_TRUE(wake.wake());
    const svc::IWakeSound& seen = sound;
    EXPECT_FALSE(seen.holds(svc::WakeHold::Standby));
    EXPECT_EQ(log, Calls{"wake"});
}

/// The supply is switched only through its port.
// uses-cert: stamp GOLD 0884-B729-335E-8718
TEST(AlarmWakePorts, TheSupplyOfTheFakeRisesAndIsReleased)
{
    Calls log;
    alarm_test::FakeWakeSupply supply{log};
    supply.power = svc::WakeSupplyState::Off;
    svc::IWakeSupply& port = supply;
    ASSERT_TRUE(port.powerOn(alarm_test::kWakeNow));
    EXPECT_EQ(port.state(), svc::WakeSupplyState::On);
    ASSERT_TRUE(port.release());
    EXPECT_EQ(port.state(), svc::WakeSupplyState::Off);
}
