// uses-cert: stamp-file GOLD 8FD8-6A02-323C-FE6E
/// @file
/// Host tests of the "power" health member.

#include <string>

#include <gtest/gtest.h>

#include "fake_analog_ports.hpp"
#include "fake_battery_fitment.hpp"
#include "fake_gpio_pin.hpp"
#include "fake_i2c_bus.hpp"
#include "power/charge_keeper.hpp"
#include "power/power_health.hpp"
#include "power/power_monitor.hpp"
#include "power_chapter_test_constants.hpp"
#include "recording_i2c_bus.hpp"
#include "power_core_test_constants.hpp"

namespace {

using power::ChargeHoldReason;
using power::ChargeState;

/// The text of the member, empty when there is none.
// uses-cert: stamp GOLD BE2D-FED0-AA2A-B440
std::string textOf(const power::PowerHealth& health)
{
    const auto value = health.renderValue();
    return value ? std::string{value->text()} : std::string{};
}

/// A status with a declared battery and a charger that answered.
// uses-cert: stamp GOLD C811-5831-F6BA-CE32
power::PowerStatus readStatus(power::FaultSet present,
                              power::VbusPresence vbus)
{
    power::PowerStatus status;
    status.battery = power::BatteryFitted::Yes;
    status.reading = power::ChargerReading{
        {power::ChargePhase::NotCharging, power::InputPower::NotGood,
         {{}, present}},
        vbus};
    return status;
}

/// The fake buses and alert line a monitor watches.
// uses-cert: stamp GOLD 0316-F2D5-D498-613C
struct FakeBoard {
    power_test::RecordingI2cBus bus;
    platform_test::FakeI2cBus gaugeBus;
    platform_test::FakeGpioPin pin;
};

/// A started charger with a declared battery, watched by a monitor.
// uses-cert: stamp GOLD 46D9-8ADC-1342-D3C3
struct MonitorRig : FakeBoard {
    // uses-cert: stamp GOLD 5F7A-A176-E197-B4D8
    MonitorRig()
    {
        (void)charger.configureSafeCharge(
            *power::ChargeLimit::make(power::kMaxCharge));
        fitment.value = power::BatteryFitted::Yes;
    }

    power::Bq25896 charger{bus};
    power::Max17048 gauge{gaugeBus};
    power::PowerAlert alert{pin};
    power_test::FakeBatteryFitment fitment;
    power::ChargeKeeper keeper{
        {charger, fitment,
         power::ChargeSafety::fromBoot(power::StartupReport{}),
         *power::ChargeLimit::make(power::kMaxCharge)}};
    power::GaugeKeeper gaugeKeeper{gauge};
    power::PowerMonitor monitor{charger, gaugeKeeper, alert, keeper};
};

}  // namespace

// uses-cert: stamp GOLD 65B5-5B9E-8379-8742
TEST(PowerMonitorReport, PublishesTheStatusWithTheDecisionOfTheRound)
{
    MonitorRig rig;
    power::PowerStatusCell cell;
    rig.monitor.observe({.status = &cell});
    ASSERT_TRUE(rig.monitor.poll(power_test::kStartMs).has_value());
    const auto report = cell.report();
    ASSERT_TRUE(report.has_value());
    EXPECT_EQ(report->charge.state, ChargeState::On);
    EXPECT_EQ(report->charge.reason, ChargeHoldReason::None);
    EXPECT_EQ(report->status.battery, power::BatteryFitted::Yes);
}

// uses-cert: stamp GOLD BDE5-C013-FC47-A1E2
TEST(PowerHealth, IsNullBeforeTheFirstRound)
{
    const power::PowerHealth health;
    EXPECT_EQ(health.name().text(), "power");
    EXPECT_FALSE(health.renderValue().has_value());
}

// uses-cert: stamp GOLD 7379-6E97-6FBD-E838
TEST(PowerHealth, WritesNullForWhatWasNotRead)
{
    power::PowerHealth health;
    health.cell().onRound({}, {});
    EXPECT_EQ(textOf(health), power_test::kUnreadPowerText);
}

// uses-cert: stamp GOLD 708D-1288-E3BB-9014
TEST(PowerHealth, WritesTheChargeTheFaultsAndTheLevel)
{
    power::PowerHealth health;
    auto status = readStatus(power::FaultSet{power::kBatteryFaultBit},
                             power::VbusPresence::Absent);
    status.gauge = power::GaugePresence::Present;
    status.level = power_test::kShownLevel;
    health.cell().onRound(status, {.state = ChargeState::Off,
                                   .reason = ChargeHoldReason::Fault});
    EXPECT_EQ(textOf(health), power_test::kFaultedPowerText);
}

// uses-cert: stamp GOLD BFFA-E511-0AA6-5298
TEST(PowerHealth, NamesAnUnidentifiedCharger)
{
    power::PowerHealth health;
    auto status = readStatus({}, power::VbusPresence::Present);
    status.gauge = power::GaugePresence::Absent;
    health.cell().onRound(
        status, {.reason = ChargeHoldReason::NotIdentified});
    EXPECT_EQ(textOf(health), power_test::kUnidentifiedPowerText);
}

// uses-cert: stamp GOLD CCDA-E9D1-6425-F0A4
TEST(PowerHealth, NamesATemperatureHold)
{
    power::PowerHealth health;
    health.cell().onRound({}, {.state = ChargeState::Off,
                               .reason = ChargeHoldReason::Temperature});
    EXPECT_NE(textOf(health).find(power_test::kTemperatureHoldText),
              std::string::npos);
}

// The state of the battery arrives after the round; the copy keeps it.
// uses-cert: stamp GOLD FD6A-E531-3C56-1175
TEST(PowerHealth, ShowsACriticalBatteryThatHoldsTheAnalog)
{
    power::PowerHealth health;
    health.cell().onBattery(power::BatteryState::Critical);
    health.cell().onRound({}, {});
    EXPECT_NE(textOf(health).find(power_test::kHeldBatteryText),
              std::string::npos);
    health.cell().onBattery(power::BatteryState::Low);
    EXPECT_NE(textOf(health).find(power_test::kLowBatteryText),
              std::string::npos);
}

// uses-cert: stamp GOLD A6EB-5482-E725-5020
TEST(PowerHealth, ShowsTheLimitReadBackAndTheFullCharge)
{
    power::PowerHealth health;
    health.cell().onFullCharge(
        power::FullCharge::make(power::StateOfCharge{power_test::kSoc91}));
    health.cell().onRound(
        {}, {.chargeLimit = core::Voltage<core::mV>{
                 power_test::kExpectedLimitMv}});
    EXPECT_NE(textOf(health).find(power_test::kCeilingText),
              std::string::npos);
    health.cell().onFullCharge(power::FullCharge::make(
        power::StateOfCharge{power_test::kSoc91AndHalf}));
    EXPECT_NE(textOf(health).find(power_test::kFullTenthText),
              std::string::npos);
}

// The preference is read at each render, so a change shows at once.
// uses-cert: stamp GOLD 87FA-20FC-E631-1778
TEST(PowerHealth, ShowsTheBoundAutomaticPowerOn)
{
    power::PowerHealth health;
    api_test::FakeAutoStore store;
    health.bindPreference(store);
    health.cell().onRound({}, {});
    EXPECT_TRUE(textOf(health).ends_with(power_test::kAutoOffText));
    store.value = power::AutoPreference::On;
    EXPECT_TRUE(textOf(health).ends_with(power_test::kAutoOnText));
}
