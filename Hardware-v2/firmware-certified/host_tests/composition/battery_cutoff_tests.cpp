// uses-cert: stamp-file GOLD C2B4-68C7-4843-FBAF
/// @file
/// Host tests of the low battery on the power side: a falling gauge, mute
/// before the analog off, the cases without action, the refused power-on.

#include <gtest/gtest.h>

#include "commands/command_dispatcher.hpp"
#include "composition/power_side.hpp"
#include "cutoff_fakes.hpp"
#include "battery_test_constants.hpp"
#include "fake_analog_preference.hpp"
#include "fake_battery_fitment.hpp"
#include "fake_core_temperature.hpp"
#include "fake_gpio_pin.hpp"
#include "fake_i2c_bus.hpp"
#include "gate_rig.hpp"
#include "person_command.hpp"
#include "platform/board_constants.hpp"
#include "power/max17048_registers.hpp"
#include "power/power_constants.hpp"
#include "power/power_status_cell.hpp"
#include "power_chapter_test_constants.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using platform::PlatformError;
using power::BatteryState;
using power_test::GaugeWord;
using power_test::kOneSecond;

/// The chips the side reads.
// uses-cert: stamp GOLD 7FAD-B79F-60F8-3FA4
struct Chips {
    // uses-cert: stamp GOLD 2F51-18AD-D2B0-85C9
    Chips() { alertPin.setInputLevel(core::PinLevel::High); }

    power_test::RecordingI2cBus chargerBus;
    platform_test::FakeI2cBus gaugeBus;
    platform_test::FakeGpioPin alertPin;
    power::Bq25896 charger{chargerBus};
    power::Max17048 gauge{gaugeBus};
    power::PowerAlert alert{alertPin};
};

/// The stores and the command layer of the side.
// uses-cert: stamp GOLD F494-7C80-1701-C37B
struct Stores {
    power_test::FakeBatteryFitment fitment;
    power_test::FakeAnalogPreference preference;
    power_test::FakeCoreTemperature temperature;
    commands::CommandDispatcher dispatcher;
};

/// What the low battery acts on and where it publishes.
// uses-cert: stamp GOLD FB1A-E7B1-58F9-EA4C
struct Watched {
    composition_test::FakeCutoff cutoff;
    power::PowerStatusCell cell;
};

/// The power side on the battery alone, ticked once a second.
// uses-cert: stamp GOLD 06C7-D45E-D60F-548A
struct BatteryRig {
    // uses-cert: stamp GOLD A48E-0E1B-3717-89BD
    BatteryRig()
    {
        watched.cutoff.standby.enable = &domain.enable;
        word(power::kRegVersion,
             {power_test::kVersionHighByte, power_test::kVersionLowByte});
        cellReads(power_test::kVcellHealthy, power_test::kSocHealthy);
    }

    // uses-cert: stamp GOLD F1BC-7085-642D-7E5C
    void word(power::GaugeRegister reg, const GaugeWord& value)
    {
        chips.gaugeBus.setRegister(platform::kAddrMax17048, reg.value(),
                                   {value.high, value.low});
    }

    // uses-cert: stamp GOLD 5150-A7A9-11F1-82DC
    void cellReads(const GaugeWord& vcell, const GaugeWord& soc)
    {
        word(power::kRegVcell, vcell);
        word(power::kRegSoc, soc);
    }

    // uses-cert: stamp GOLD BD63-0E00-8696-B7A5
    void plugUsb()
    {
        chips.chargerBus.setByte(power::kRegInputAdc,
                                 power::kVbusGoodBit.value());
    }

    // uses-cert: stamp GOLD 1721-9580-182C-9D6F
    void start()
    {
        composition::StartFacts facts{
            .charge =
                power::ChargeSafety::fromBoot(power::StartupReport{}),
            .guard = boot::GuardAction::ContinueBoot,
            .cutoff = watched.cutoff.ports()};
        facts.observers.battery = &watched.cell;
        facts.observers.status = &watched.cell;
        side.start(facts);
    }

    // uses-cert: stamp GOLD A690-6C3F-AED0-E211
    platform::PlatformStatus turnOn()
    {
        return side.control().turnOn(power_test::command(), now);
    }

    // uses-cert: stamp GOLD 047E-3CEF-8846-B99C
    void run(int seconds)
    {
        for (int second = 0; second < seconds; ++second) {
            side.tick(now);
            now = now + kOneSecond;
        }
    }

    // uses-cert: stamp GOLD 01B2-FD5A-0855-7828
    void runWithGaugeFailing(PlatformError error)
    {
        for (int second = 0; second < power_test::kSecondsLong; ++second) {
            chips.gaugeBus.failNext(error);
            run(1);
        }
    }

    // uses-cert: stamp GOLD 1B9D-9392-E6F7-E9FC
    [[nodiscard]] bool analogOn() const
    {
        return domain.enable.outputLevel() == core::PinLevel::High;
    }

    // uses-cert: stamp GOLD 2B62-B161-FE04-AE43
    [[nodiscard]] BatteryState state() const
    {
        return watched.cell.report().value().battery;
    }

    Chips chips;
    platform_test::FakePowerDomain domain;
    Stores stores;
    Watched watched;
    composition::PowerSide side{
        composition::PowerParts{.charger = chips.charger,
                                .limit = *power::ChargeLimit::make(
                                    power::kMaxCharge),
                                .gauge = chips.gauge,
                                .alert = chips.alert,
                                .conditions = {stores.fitment,
                                               stores.temperature},
                                .gate = domain.gate,
                                .preference = stores.preference},
        stores.dispatcher};
    core::Instant<core::ms> now{power_test::kStart};
};

/// Starts the side with the analog on over a healthy cell.
// uses-cert: stamp GOLD C252-0744-F2AB-939E
void powerOn(BatteryRig& rig)
{
    rig.start();
    ASSERT_TRUE(rig.turnOn().has_value());
    rig.run(1);
}

/// Lets the cell fall to critical and runs well past the debounce.
// uses-cert: stamp GOLD 3828-2061-7BD2-EE88
void fallToCritical(BatteryRig& rig)
{
    rig.cellReads(power_test::kVcellCritical, power_test::kSocHealthy);
    rig.run(power_test::kSecondsLong);
}

/// Expects a domain left on and nothing muted.
// uses-cert: stamp GOLD F804-2888-39C9-8B61
void expectUntouched(const BatteryRig& rig)
{
    EXPECT_TRUE(rig.analogOn());
    EXPECT_EQ(rig.watched.cutoff.standby.entries, 0);
}

}  // namespace

// uses-cert: stamp GOLD FD9B-9D2A-99C1-1F51
TEST(BatteryCutoff, MutesThenShutsTheAnalogAfterThirtySeconds)
{
    BatteryRig rig;
    powerOn(rig);
    rig.cellReads(power_test::kVcellCritical, power_test::kSocHealthy);
    rig.run(power_test::kSecondsBefore);
    expectUntouched(rig);
    rig.run(1);
    EXPECT_FALSE(rig.analogOn());
    EXPECT_EQ(rig.watched.cutoff.standby.entries, 1);
    EXPECT_EQ(rig.watched.cutoff.standby.entriesWhilePowered, 1);
    EXPECT_EQ(rig.state(), BatteryState::Critical);
}

// uses-cert: stamp GOLD D415-A4A0-E88C-FE32
TEST(BatteryCutoff, ActsOnTheChargeAlone)
{
    BatteryRig rig;
    powerOn(rig);
    rig.cellReads(power_test::kVcellHealthy, power_test::kSocCritical);
    rig.run(power_test::kSecondsLong);
    EXPECT_FALSE(rig.analogOn());
}

// uses-cert: stamp GOLD A5C6-47E4-FC8B-F691
TEST(BatteryCutoff, OnlyWarnsWhenLow)
{
    BatteryRig rig;
    powerOn(rig);
    rig.cellReads(power_test::kVcellLow, power_test::kSocHealthy);
    rig.run(power_test::kSecondsLong);
    expectUntouched(rig);
    EXPECT_EQ(rig.state(), BatteryState::Low);
    EXPECT_TRUE(rig.turnOn().has_value());
}

// uses-cert: stamp GOLD 1389-B17B-B894-EE5E
TEST(BatteryCutoff, IgnoresADipOfTwentyNineSeconds)
{
    BatteryRig rig;
    powerOn(rig);
    rig.cellReads(power_test::kVcellCritical, power_test::kSocHealthy);
    rig.run(power_test::kSecondsShort);
    rig.cellReads(power_test::kVcellHealthy, power_test::kSocHealthy);
    rig.run(power_test::kSecondsLong);
    expectUntouched(rig);
}

// uses-cert: stamp GOLD 0C78-2B2E-70EA-23E7
TEST(BatteryCutoff, NeverActsWithUsb)
{
    BatteryRig rig;
    rig.plugUsb();
    powerOn(rig);
    fallToCritical(rig);
    expectUntouched(rig);
    EXPECT_EQ(rig.state(), BatteryState::Normal);
}

// A gauge that does not acknowledge its probe is Absent.
// uses-cert: stamp GOLD FB22-586C-B68C-76AB
TEST(BatteryCutoff, NeverActsWithoutAGauge)
{
    BatteryRig rig;
    powerOn(rig);
    rig.cellReads(power_test::kVcellCritical, power_test::kSocHealthy);
    rig.runWithGaugeFailing(PlatformError::Nack);
    expectUntouched(rig);
    EXPECT_EQ(rig.state(), BatteryState::Unknown);
    EXPECT_EQ(rig.watched.cell.latest().gauge,
              power::GaugePresence::Absent);
}

// uses-cert: stamp GOLD 3473-0427-C0A9-15FB
TEST(BatteryCutoff, NeverActsWhileTheInputCannotBeRead)
{
    BatteryRig rig;
    powerOn(rig);
    rig.chips.chargerBus.inject({.refusedRead = power::kRegInputAdc});
    fallToCritical(rig);
    expectUntouched(rig);
    EXPECT_EQ(rig.state(), BatteryState::Unknown);
}

// uses-cert: stamp GOLD 4BAE-D346-E049-A000
TEST(BatteryCutoff, NeverActsWhileTheGaugeFails)
{
    BatteryRig rig;
    powerOn(rig);
    rig.cellReads(power_test::kVcellCritical, power_test::kSocHealthy);
    rig.runWithGaugeFailing(PlatformError::Timeout);
    expectUntouched(rig);
    EXPECT_EQ(rig.state(), BatteryState::Unknown);
}

// uses-cert: stamp GOLD 55A1-A18C-767E-AD83
TEST(BatteryCutoff, WaitsForTheUpdateToEnd)
{
    BatteryRig rig;
    powerOn(rig);
    rig.watched.cutoff.update.running = true;
    fallToCritical(rig);
    expectUntouched(rig);
    rig.watched.cutoff.update.running = false;
    rig.run(1);
    EXPECT_FALSE(rig.analogOn());
}

// uses-cert: stamp GOLD 99E4-7F58-B8DB-2FFD
TEST(BatteryCutoff, RefusesThePowerOnWhileCriticalWithoutUsb)
{
    BatteryRig rig;
    powerOn(rig);
    fallToCritical(rig);
    const auto refused = rig.turnOn();
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.error(), PlatformError::BatteryCritical);
    EXPECT_EQ(rig.side.control().state(rig.now).lastRefusal,
              power::Refusal::BatteryCritical);
    EXPECT_FALSE(rig.analogOn());
}

// uses-cert: stamp GOLD ECED-E2D8-F5FC-C354
TEST(BatteryCutoff, AllowsThePowerOnAgainWithUsb)
{
    BatteryRig rig;
    powerOn(rig);
    fallToCritical(rig);
    rig.plugUsb();
    rig.run(1);
    EXPECT_TRUE(rig.turnOn().has_value());
    rig.run(power_test::kSecondsLong);
    EXPECT_TRUE(rig.analogOn());
}

// uses-cert: stamp GOLD AC81-56EB-A0D9-C852
TEST(BatteryCutoff, HoldsTheStoredPreferenceUntilUsb)
{
    BatteryRig rig;
    rig.stores.preference.value = power::AutoPreference::On;
    rig.start();
    fallToCritical(rig);
    ASSERT_TRUE(rig.side.markBootComplete(rig.now).has_value());
    rig.run(power_test::kSecondsLong);
    EXPECT_FALSE(rig.analogOn());
    rig.plugUsb();
    rig.run(power_test::kSecondsShort);
    EXPECT_TRUE(rig.analogOn());
}

// A round that cannot read does not lift the hold of a critical cell.
// uses-cert: stamp GOLD CF6F-CBD3-1214-9735
TEST(BatteryCutoff, KeepsTheHoldOnARoundThatCannotRead)
{
    BatteryRig rig;
    powerOn(rig);
    fallToCritical(rig);
    rig.chips.gaugeBus.failNext(PlatformError::Timeout);
    rig.run(1);
    ASSERT_EQ(rig.state(), BatteryState::Unknown);
    EXPECT_EQ(rig.turnOn().error(), PlatformError::BatteryCritical);
    rig.chips.chargerBus.inject({.refusedRead = power::kRegInputAdc});
    rig.run(1);
    EXPECT_EQ(rig.turnOn().error(), PlatformError::BatteryCritical);
    EXPECT_FALSE(rig.analogOn());
}

// USB present lifts the hold even while the gauge cannot be read.
// uses-cert: stamp GOLD 37AA-7C7F-0090-F85F
TEST(BatteryCutoff, UsbLiftsTheHoldWithoutAGaugeReading)
{
    BatteryRig rig;
    powerOn(rig);
    fallToCritical(rig);
    rig.plugUsb();
    rig.chips.gaugeBus.failNext(PlatformError::Timeout);
    rig.run(1);
    EXPECT_TRUE(rig.turnOn().has_value());
}

// The latch keeps its holds until a valid reading.
// uses-cert: stamp GOLD 8F90-B999-9E27-A5C1
TEST(BatteryLatch, AnUnreadRoundChangesNoHold)
{
    power::BatteryLatch latch;
    latch.note(BatteryState::Unknown);
    EXPECT_FALSE(latch.holdsUpdate());
    latch.note(BatteryState::Low);
    latch.note(BatteryState::Unknown);
    EXPECT_TRUE(latch.holdsUpdate());
    EXPECT_FALSE(latch.holdsAnalog());
    latch.note(BatteryState::Critical);
    latch.note(BatteryState::Unknown);
    EXPECT_TRUE(latch.holdsAnalog());
    latch.note(BatteryState::Low);
    EXPECT_FALSE(latch.holdsAnalog());
    latch.note(BatteryState::Normal);
    EXPECT_FALSE(latch.holdsUpdate());
}
