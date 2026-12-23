// uses-cert: stamp-file GOLD 08B6-95FB-5293-31D6
/// @file
/// Host tests of what the power status says of the ADC of the charger.

#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "measurement_test_constants.hpp"
#include "monitor_rig.hpp"
#include "power/bq25896_registers.hpp"
#include "power/charger_measurements.hpp"

namespace {

using platform::PlatformError;
using power::GaugePresence;
using power_test::kExpectedPollMs;
using power_test::kStartMs;
using power_test::MonitorRig;

/// Sets the ADC results as a finished conversion would leave them.
// uses-cert: stamp GOLD E45C-0588-A4E4-06AA
void convert(MonitorRig& rig, const power::AdcBytes& bytes)
{
    const auto& [battery, system, input, current] = bytes;
    rig.bus.setByte(power::kRegBatteryAdc, battery.value());
    rig.bus.setByte(power::kRegSystemAdc, system.value());
    rig.bus.setByte(power::kRegInputAdc, input.value());
    rig.bus.setByte(power::kRegCurrentAdc, current.value());
    rig.bus.setByte(power::kRegAdcControl, power_test::kAdcControlResetByte);
}

/// Board 3: a battery and no USB.
const power::AdcBytes kBatteryOnly{
    power::ChargerByte{power_test::kBoardBatteryCode},
    power::ChargerByte{power_test::kBoardSystemCode},
    power::ChargerByte{power_test::kCodeZero},
    power::ChargerByte{power_test::kCodeZero}};

/// Charging on USB.
const power::AdcBytes kOnUsb{
    power::ChargerByte{power_test::kBoardBatteryCode},
    power::ChargerByte{power_test::kBoardSystemCode},
    power::ChargerByte{power_test::kUsbInputByte},
    power::ChargerByte{power_test::kUsbChargeCode}};

/// Polls, lets the conversion end with these results and polls again.
// uses-cert: stamp GOLD 07ED-998C-BD65-59B7
void measure(MonitorRig& rig, const power::AdcBytes& bytes)
{
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    convert(rig, bytes);
    ASSERT_TRUE(rig.monitor.poll(kStartMs + kExpectedPollMs).has_value());
}

/// Puts a gauge with this VCELL on the bus and measures with the results.
// uses-cert: stamp GOLD 5655-7870-CA8F-FC8D
void measureAtCell(MonitorRig& rig, std::vector<std::uint8_t> vcell,
                   const power::AdcBytes& bytes)
{
    rig.addGauge();
    rig.gaugeWord(power::kRegVcell, std::move(vcell));
    measure(rig, bytes);
}

}  // namespace

// uses-cert: stamp GOLD 13BF-A399-0C24-6F97
TEST(PowerMonitorReading, HasNoMeasurementBeforeItsOwnConversion)
{
    MonitorRig rig;
    convert(rig, kOnUsb);
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    ASSERT_TRUE(rig.monitor.last().reading.has_value());
    EXPECT_FALSE(rig.monitor.last().reading->measured.has_value());
    EXPECT_EQ(rig.bus.byteAt(power::kRegAdcControl),
              power_test::kAdcControlStartedByte);
}

// uses-cert: stamp GOLD AB1C-8A4E-9843-D943
TEST(PowerMonitorReading, HasNoMeasurementWhileTheConversionRuns)
{
    MonitorRig rig;
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    ASSERT_TRUE(rig.monitor.poll(kStartMs + kExpectedPollMs).has_value());
    EXPECT_FALSE(rig.monitor.last().reading->measured.has_value());
}

// uses-cert: stamp GOLD 6DB6-7C41-2138-C6AD
TEST(PowerMonitorReading, ReadsTheBatteryWithoutUsb)
{
    MonitorRig rig;
    rig.addGauge();
    measure(rig, kBatteryOnly);
    const auto& reading = rig.monitor.last().reading.value();
    EXPECT_EQ(reading.vbus, power::VbusPresence::Absent);
    EXPECT_EQ(reading.status.phase, power::ChargePhase::NotCharging);
    EXPECT_EQ(reading.status.input, power::InputPower::NotGood);
    EXPECT_EQ(reading.measured.value().battery.value(),
              power_test::kBoardBatteryMv);
    EXPECT_EQ(reading.measured.value().charge.value(), 0);
}

// uses-cert: stamp GOLD E4DB-BBAE-E65C-9219
TEST(PowerMonitorReading, ReadsAChargeOnUsb)
{
    MonitorRig rig;
    rig.bus.setByte(power::kRegStatus, power_test::kStatusFastChargeByte);
    measure(rig, kOnUsb);
    const auto& reading = rig.monitor.last().reading.value();
    EXPECT_EQ(reading.vbus, power::VbusPresence::Present);
    EXPECT_EQ(reading.status.phase, power::ChargePhase::FastCharge);
    EXPECT_EQ(reading.measured.value().input.value(),
              power_test::kUsbInputMv);
    EXPECT_EQ(reading.measured.value().charge.value(),
              power_test::kUsbChargeMa);
}

// uses-cert: stamp GOLD 6C41-690B-897B-D940
TEST(PowerMonitorReading, KeepsNothingOfAChargerThatDoesNotAnswer)
{
    MonitorRig rig;
    measure(rig, kOnUsb);
    rig.bus.inject({.refusedRead = power::kRegStatus});
    EXPECT_FALSE(rig.monitor.poll(power_test::kThirdRoundMs));
    EXPECT_FALSE(rig.monitor.last().reading.has_value());
    rig.bus.inject({});
    convert(rig, kOnUsb);
    ASSERT_TRUE(rig.monitor.poll(power_test::kFourthRoundMs));
    EXPECT_FALSE(rig.monitor.last().reading->measured.has_value());
}

// uses-cert: stamp GOLD D39C-373D-F00C-84C9
TEST(PowerMonitorReading, LeavesOutWhatCannotBeRead)
{
    MonitorRig rig;
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    convert(rig, kOnUsb);
    rig.bus.inject({.refusedRead = power::kRegInputAdc});
    ASSERT_TRUE(rig.monitor.poll(kStartMs + kExpectedPollMs));
    EXPECT_FALSE(rig.monitor.last().reading->vbus.has_value());
    EXPECT_FALSE(rig.monitor.last().reading->measured.has_value());
}

// uses-cert: stamp GOLD 3AF3-0205-B2ED-1F42
TEST(PowerMonitorReading, DoesNotReadAConversionThatDidNotStart)
{
    MonitorRig rig;
    rig.bus.setByte(power::kRegAdcControl,
                    power_test::kAdcControlContinuousByte);
    rig.bus.inject({.stuckWrite = power::kRegAdcControl});
    measure(rig, kOnUsb);
    EXPECT_FALSE(rig.monitor.last().reading->measured.has_value());
}

// uses-cert: stamp GOLD 7D80-E072-C2F5-17A1
TEST(PowerMonitorReading, DropsTheAdcBelowSysMinWithoutUsb)
{
    MonitorRig rig;
    rig.addGauge();
    rig.gaugeWord(power::kRegVcell, {power_test::kLowVcellHighByte,
                                     power_test::kLowVcellLowByte});
    measure(rig, kBatteryOnly);
    EXPECT_FALSE(rig.monitor.last().reading->measured.has_value());
}

// uses-cert: stamp GOLD B985-E099-8E91-1BCB
TEST(PowerMonitorReading, DropsTheAdcAtSysMinWithoutUsb)
{
    MonitorRig rig;
    measureAtCell(rig, {power_test::kSysMinVcellHighByte,
                        power_test::kSysMinVcellLowByte}, kBatteryOnly);
    EXPECT_EQ(rig.monitor.last().level.value().voltage.value(),
              power_test::kSysMinCellMv);
    EXPECT_FALSE(rig.monitor.last().reading->measured.has_value());
}

// uses-cert: stamp GOLD 1B09-6BB2-D192-E3F9
TEST(PowerMonitorReading, KeepsTheAdcJustAboveSysMinWithoutUsb)
{
    MonitorRig rig;
    measureAtCell(rig, {power_test::kSysMinVcellHighByte,
                        power_test::kAboveSysMinVcellLowByte}, kBatteryOnly);
    EXPECT_EQ(rig.monitor.last().level.value().voltage.value(),
              power_test::kAboveSysMinCellMv);
    EXPECT_TRUE(rig.monitor.last().reading->measured.has_value());
}

// uses-cert: stamp GOLD 6782-D0FC-57C6-27F4
TEST(PowerMonitorReading, KeepsTheAdcOfALowCellOnUsb)
{
    MonitorRig rig;
    rig.bus.setByte(power::kRegStatus, power_test::kStatusFastChargeByte);
    measureAtCell(rig, {power_test::kLowVcellHighByte,
                        power_test::kLowVcellLowByte}, kOnUsb);
    const auto& reading = rig.monitor.last().reading.value();
    EXPECT_EQ(reading.status.input, power::InputPower::Good);
    EXPECT_TRUE(reading.measured.has_value());
}

// uses-cert: stamp GOLD 3897-429C-C0D1-4EBF
TEST(PowerMonitorReading, KeepsTheChargerWithoutAGauge)
{
    MonitorRig rig;
    measure(rig, kBatteryOnly);
    EXPECT_EQ(rig.monitor.last().gauge, GaugePresence::Absent);
    EXPECT_FALSE(rig.monitor.last().level.has_value());
    EXPECT_TRUE(rig.monitor.last().reading->measured.has_value());
}

// uses-cert: stamp GOLD 7EC3-7071-4FCA-7952
TEST(PowerMonitorReading, SaysWhyTheGaugeWasNotRead)
{
    MonitorRig rig;
    rig.addGauge();
    rig.gaugeWord(power::kRegVersion, {0, 0});
    EXPECT_FALSE(rig.monitor.poll(kStartMs));
    EXPECT_EQ(rig.monitor.last().gaugeFault, power::GaugeFault::NotAGauge);
    rig.gaugeBus.failNext(PlatformError::Timeout);
    EXPECT_FALSE(rig.monitor.poll(kStartMs + kExpectedPollMs));
    EXPECT_EQ(rig.monitor.last().gaugeFault, power::GaugeFault::BusError);
}
