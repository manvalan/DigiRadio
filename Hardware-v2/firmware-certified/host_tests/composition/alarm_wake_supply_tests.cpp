// uses-cert: stamp-file GOLD AC3B-FA94-8D41-AB12
/// @file
/// Tests of the supply of the wake sequence over the real analog control.

#include <gtest/gtest.h>

#include "commands/command_dispatcher.hpp"
#include "composition/alarm_wake_supply.hpp"
#include "fake_analog_preference.hpp"
#include "gate_rig.hpp"
#include "person_command.hpp"
#include "platform/board_constants.hpp"
#include "power/analog_control.hpp"
#include "../power_core/fake_auto_policy.hpp"

namespace {

using svc::WakeSupplyState;

/// When the alarm asks.
constexpr core::Instant<core::ms> kAsked{core::Delay<core::ms>{0}};
/// When a domain powered at kAsked has settled.
constexpr core::Instant<core::ms> kSettled = kAsked + platform::kAnalogSettle;

/// A clock the test sets.
// uses-cert: stamp GOLD 209A-7726-DECE-653B
class SetClock final : public core::IMonotonicClock {
public:
    /// The instant the test chose.
    // uses-cert: stamp GOLD 90C6-A454-4FA3-263F
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return at;
    }

    /// What now() answers.
    core::Instant<core::ms> at{kSettled};
};

/// The real analog control of a fake domain, with what may refuse it.
// uses-cert: stamp GOLD 2D62-6D5E-4369-0EC2
struct Domain {
    platform_test::FakePowerDomain power;
    power_test::FakeAnalogPreference preference;
    power::BootPresetLatch latch;
    power::BatteryLatch battery;
    power::AnalogControl control{
        power.gate,
        power::ChargeSafety::fromBoot(
            platform::PlatformResult<power::StartupReport>{
                power::StartupReport{}}),
        {preference, latch, battery}};
};

/// The supply over the domain, the policy allowing.
// uses-cert: stamp GOLD 0E4A-5B1A-5BDB-E546
struct SupplyRig {
    /// Lets the policy allow the power-on of an alarm.
    // uses-cert: stamp GOLD D0CB-BF94-0D48-0165
    SupplyRig() noexcept { policy.alarmPowerOn = true; }

    /// A person switches the domain on.
    // uses-cert: stamp GOLD C923-7BC5-0849-3775
    void personOn()
    {
        EXPECT_TRUE(
            analog.control.turnOn(power_test::command(), kAsked));
    }

    /// A person switches the domain off.
    // uses-cert: stamp GOLD 050E-0E4A-C65A-D1A8
    void personOff()
    {
        EXPECT_TRUE(analog.control.turnOff(power_test::command()));
    }

    Domain analog;
    power_test::FakeAutoPolicy policy;
    const commands::CommandDispatcher dispatcher;
    SetClock clock;
    composition::AlarmWakeSupply supply{{dispatcher, policy, analog.control,
                                         analog.power.gate, clock}};
};

}  // namespace

// uses-cert: stamp GOLD A306-AE36-B0CD-8055
TEST(AlarmWakeSupply, APolicyThatRefusesIsForbiddenAndPowersNothing)
{
    SupplyRig rig;
    rig.policy.alarmPowerOn = false;

    EXPECT_EQ(rig.supply.mayPowerOn(kAsked).error(),
              svc::WakeSupplyRefusal::Forbidden);
    EXPECT_EQ(rig.supply.powerOn(kAsked).error(),
              svc::WakeSupplyError::Failed);
    EXPECT_EQ(rig.supply.state(), WakeSupplyState::Off);
}

// uses-cert: stamp GOLD C3CC-CC8F-709D-31FC
TEST(AlarmWakeSupply, AnOtaLockIsAnUpdate)
{
    SupplyRig rig;
    rig.policy.alarmPowerOn = false;
    rig.analog.power.gate.lockForOta();

    EXPECT_EQ(rig.supply.mayPowerOn(kAsked).error(),
              svc::WakeSupplyRefusal::Updating);
}

// uses-cert: stamp GOLD 8BB3-03FD-2927-7476
TEST(AlarmWakeSupply, PowersOnWithTheTokenOfTheAlarm)
{
    SupplyRig rig;

    EXPECT_TRUE(rig.supply.mayPowerOn(kAsked));
    ASSERT_TRUE(rig.supply.powerOn(kAsked));
    rig.clock.at = kAsked;
    EXPECT_EQ(rig.supply.state(), WakeSupplyState::Settling);
    rig.clock.at = kSettled;
    EXPECT_EQ(rig.supply.state(), WakeSupplyState::On);
    EXPECT_EQ(rig.analog.control.state(kSettled).lastOrigin,
              power::PowerOrigin::Alarm);
}

// uses-cert: stamp GOLD 2A5B-4A0E-54B0-C5CF
TEST(AlarmWakeSupply, ReleaseSwitchesOffItsOwnPowerOnOnce)
{
    SupplyRig rig;
    ASSERT_TRUE(rig.supply.powerOn(kAsked));

    EXPECT_TRUE(rig.supply.release());
    EXPECT_EQ(rig.supply.state(), WakeSupplyState::Off);
    rig.personOn();
    EXPECT_TRUE(rig.supply.release());
    EXPECT_EQ(rig.supply.state(), WakeSupplyState::On);
}

// uses-cert: stamp GOLD 6BC1-A7E2-9A62-E4F7
TEST(AlarmWakeSupply, ReleaseLeavesADomainThatWasAlreadyOn)
{
    SupplyRig rig;
    rig.personOn();
    ASSERT_TRUE(rig.supply.powerOn(kAsked));

    EXPECT_TRUE(rig.supply.release());
    EXPECT_EQ(rig.supply.state(), WakeSupplyState::On);
}

// uses-cert: stamp GOLD AD35-DFD9-C07B-7D49
TEST(AlarmWakeSupply, ReleaseLeavesADomainAPersonPoweredAgain)
{
    SupplyRig rig;
    ASSERT_TRUE(rig.supply.powerOn(kAsked));
    rig.personOff();
    rig.personOn();

    EXPECT_TRUE(rig.supply.release());
    EXPECT_EQ(rig.supply.state(), WakeSupplyState::On);
}

// uses-cert: stamp GOLD C461-C342-6119-0888
TEST(AlarmWakeSupply, AFailedPowerOnIsFailedAndKeepsNothing)
{
    SupplyRig rig;
    rig.analog.power.enable.failNext(platform::PlatformError::Driver);

    EXPECT_EQ(rig.supply.powerOn(kAsked).error(),
              svc::WakeSupplyError::Failed);
    EXPECT_EQ(rig.supply.state(), WakeSupplyState::Off);
    rig.personOn();
    EXPECT_TRUE(rig.supply.release());
    EXPECT_EQ(rig.supply.state(), WakeSupplyState::On);
}

// uses-cert: stamp GOLD 8E91-CAE4-8534-74AB
TEST(AlarmWakeSupply, AFailedSwitchOffIsFailed)
{
    SupplyRig rig;
    ASSERT_TRUE(rig.supply.powerOn(kAsked));
    rig.analog.power.enable.failNext(platform::PlatformError::Driver);

    EXPECT_EQ(rig.supply.release().error(), svc::WakeSupplyError::Failed);
}

// uses-cert: stamp GOLD D54B-D647-6230-7425
TEST(AlarmWakeSupply, AReleaseAfterAFailedSwitchOffTriesAgain)
{
    SupplyRig rig;
    ASSERT_TRUE(rig.supply.powerOn(kAsked));
    rig.analog.power.enable.failNext(platform::PlatformError::Driver);
    ASSERT_FALSE(rig.supply.release());

    EXPECT_TRUE(rig.supply.release());
    EXPECT_EQ(rig.supply.state(), WakeSupplyState::Off);
}

// uses-cert: stamp GOLD E3A9-B88F-AD35-E9C1
TEST(AlarmWakeSupply, AHandOverLeavesThePersonsRadioOn)
{
    SupplyRig rig;
    ASSERT_TRUE(rig.supply.powerOn(kAsked));
    rig.supply.handOver();

    EXPECT_TRUE(rig.supply.release());
    EXPECT_EQ(rig.supply.state(), WakeSupplyState::On);
}

// uses-cert: stamp GOLD ACFF-3D0C-9D03-F186
TEST(AlarmWakeSupply, ADomainSettlingForAPersonStaysThePersons)
{
    SupplyRig rig;
    rig.personOn();
    rig.clock.at = kAsked;
    ASSERT_EQ(rig.supply.state(), WakeSupplyState::Settling);

    ASSERT_TRUE(rig.supply.powerOn(kAsked));
    EXPECT_EQ(rig.analog.control.state(kAsked).lastOrigin,
              power::PowerOrigin::Command);
    EXPECT_TRUE(rig.supply.release());
    EXPECT_EQ(rig.supply.state(), WakeSupplyState::Settling);
}

// uses-cert: stamp GOLD B2BF-2FEF-AAFE-9041
TEST(AlarmWakeSupply, ASecondAlarmLeavesTheRadioTheFirstHandedOver)
{
    // Verifica 3 on PR 338: the next alarm fires while the person still
    // listens to the radio the first one handed over.
    SupplyRig rig;
    ASSERT_TRUE(rig.supply.powerOn(kAsked));
    rig.supply.handOver();
    ASSERT_TRUE(rig.supply.powerOn(kSettled));

    EXPECT_TRUE(rig.supply.release());
    EXPECT_EQ(rig.supply.state(), WakeSupplyState::On);
}
