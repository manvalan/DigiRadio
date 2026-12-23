// uses-cert: stamp-file GOLD 1FD0-A638-9889-0798
/// @file
/// Host tests of the periodic power status.

#include <algorithm>

#include <gtest/gtest.h>

#include "fake_battery_fitment.hpp"
#include "fake_gpio_pin.hpp"
#include "fake_i2c_bus.hpp"
#include "platform/board_constants.hpp"
#include "power/bq25896_registers.hpp"
#include "power/charge_keeper.hpp"
#include "power/max17048_registers.hpp"
#include "power/power_constants.hpp"
#include "power/power_monitor.hpp"
#include "power/power_observers.hpp"
#include "power_chapter_test_constants.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using platform::PlatformError;
using power::AlertState;
using power::ChargerHealth;
using power::GaugePresence;
using power_test::kExpectedPollMs;
using power_test::kStartMs;

/// The fake buses and alert line a monitor watches.
// uses-cert: stamp GOLD BCC3-7F63-E389-D573
struct FakeBoard {
    /// Bus of the charger.
    power_test::RecordingI2cBus bus;
    /// Bus of the gauge.
    platform_test::FakeI2cBus gaugeBus;
    /// The alert line.
    platform_test::FakeGpioPin pin;
};

/// A monitor over a fake charger, gauge and alert line.
// uses-cert: stamp GOLD 7A6A-2326-9786-284B
struct MonitorRig : FakeBoard {
    // uses-cert: stamp GOLD DB84-BB0E-957C-491E
    MonitorRig() { pin.setInputLevel(core::PinLevel::High); }

    /// Puts a MAX17048 on the bus.
    // uses-cert: stamp GOLD 59D4-C605-8545-83B8
    void addGauge()
    {
        gaugeWord(power::kRegVersion, {power_test::kVersionHighByte,
                                       power_test::kVersionLowByte});
        gaugeWord(power::kRegVcell, {power_test::kVcellHighByte,
                                     power_test::kVcellLowByte});
        gaugeWord(power::kRegSoc,
                  {power_test::kSocHighByte, power_test::kSocLowByte});
    }

    /// Sets one gauge register.
    // uses-cert: stamp GOLD 6076-7B2F-D846-1401
    void gaugeWord(power::GaugeRegister reg, std::vector<std::uint8_t> bytes)
    {
        gaugeBus.setRegister(
            platform::kAddrMax17048, reg.value(), std::move(bytes));
    }

    power::Bq25896 charger{bus};
    power::Max17048 gauge{gaugeBus};
    power::PowerAlert alert{pin};
    power_test::FakeBatteryFitment fitment;
    power::ChargeKeeper keeper{
        {charger, fitment,
         power::ChargeSafety::fromBoot(power::StartupReport{})}};
    power::PowerMonitor monitor{charger, gauge, alert, keeper};
};

/// The byte of one answer of REG0C.
// uses-cert: stamp GOLD 1C90-6B8B-4D9A-8150
std::uint8_t byteOf(power::FaultSet faults)
{
    return faults.raw().value();
}

/// Keeps every reading the monitor hands to its observers.
// uses-cert: stamp GOLD 440B-E2CB-B954-7F09
class ReadingRecorder final : public power::IChargerObserver,
                              public power::IGaugeObserver {
public:
    /// Charger readings, oldest first.
    std::vector<platform::PlatformResult<power::ChargerStatus>> charger;
    /// Gauge readings, oldest first.
    std::vector<platform::PlatformResult<power::GaugeReading>> gauge;
    /// Clock reading of the latest one.
    std::uint32_t atMs = 0;

    // uses-cert: stamp GOLD 5450-5E13-9CE5-C5CF
    void onStatus(
        const platform::PlatformResult<power::ChargerStatus>& status,
        std::uint32_t nowMs) override
    {
        charger.push_back(status);
        atMs = nowMs;
    }

    // uses-cert: stamp GOLD 9F36-7656-A2F5-B34E
    void onReading(
        const platform::PlatformResult<power::GaugeReading>& reading,
        std::uint32_t nowMs) override
    {
        gauge.push_back(reading);
        atMs = nowMs;
    }
};

/// Notes REG01 as it is when the monitor hands over a charger reading.
// uses-cert: stamp GOLD 2B81-F6AA-85DA-895F
class ChargeConfigWitness final : public power::IChargerObserver {
public:
    /// What REG01 held at the latest notification.
    std::optional<std::uint8_t> seen;

    /// Looks at the registers behind the bus.
    // uses-cert: stamp GOLD E19F-D9E6-8423-4195
    explicit ChargeConfigWitness(power_test::RecordingI2cBus& bus) noexcept
        : bus_{bus}
    {
    }

    // uses-cert: stamp GOLD 6600-7470-EAF0-30E2
    void onStatus(const platform::PlatformResult<power::ChargerStatus>&,
                  std::uint32_t) override
    {
        seen = bus_.byteAt(power::kRegPowerOnConfig);
    }

private:
    power_test::RecordingI2cBus& bus_;
};

/// Sets the ADC results as a finished conversion would leave them.
// uses-cert: stamp GOLD FDFB-3C2D-FC60-516D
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
// uses-cert: stamp GOLD 7438-6447-AE3B-015D
void measure(MonitorRig& rig, const power::AdcBytes& bytes)
{
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    convert(rig, bytes);
    ASSERT_TRUE(rig.monitor.poll(kStartMs + kExpectedPollMs).has_value());
}

}  // namespace

// uses-cert: stamp GOLD 614E-C684-D899-7EFC
TEST(PowerMonitor, KnowsNothingBeforeTheFirstPoll)
{
    MonitorRig rig;
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Unknown);
    EXPECT_EQ(rig.monitor.last().gauge, GaugePresence::Unknown);
    EXPECT_EQ(rig.monitor.last().alert, AlertState::Unknown);
    EXPECT_EQ(power::kPowerPoll.value(), kExpectedPollMs);
}

// uses-cert: stamp GOLD EFC7-8745-D53A-8919
TEST(PowerMonitor, ReportsAHealthyBoard)
{
    MonitorRig rig;
    rig.addGauge();
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Ok);
    EXPECT_EQ(rig.monitor.last().gauge, GaugePresence::Present);
    EXPECT_EQ(rig.monitor.last().level->voltage.value(),
              power_test::kExpectedCellMv);
    EXPECT_EQ(rig.monitor.last().alert, AlertState::Idle);
}

// uses-cert: stamp GOLD E6D8-CA32-784F-B973
TEST(PowerMonitor, ReportsAChargerFault)
{
    MonitorRig rig;
    rig.addGauge();
    rig.bus.setByte(power::kRegFault, power_test::kBatteryFaultByte);
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Fault);
    EXPECT_EQ(byteOf(rig.monitor.last().reading->status.faults.present),
              power_test::kBatteryFaultByte);
}

// uses-cert: stamp GOLD 1B89-FDA4-A5FF-98E6
TEST(PowerMonitor, DoesNotKnowAChargerThatCannotBeRead)
{
    MonitorRig rig;
    rig.addGauge();
    rig.bus.inject({.refusedRead = power::kRegStatus});
    const auto status = rig.monitor.poll(kStartMs);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Nack);
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Unknown);
    EXPECT_EQ(rig.monitor.last().gauge, GaugePresence::Present);
}

// uses-cert: stamp GOLD 0C64-CB1A-47C0-2DD1
TEST(PowerMonitor, ReportsAnAbsentGauge)
{
    MonitorRig rig;
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    EXPECT_EQ(rig.monitor.last().gauge, GaugePresence::Absent);
}

// uses-cert: stamp GOLD FAA7-C58E-CA5F-86CE
TEST(PowerMonitor, DoesNotKnowAGaugeThatTimesOut)
{
    MonitorRig rig;
    rig.addGauge();
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    rig.gaugeBus.failNext(PlatformError::Timeout);
    const auto status = rig.monitor.poll(kStartMs + kExpectedPollMs);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Timeout);
    EXPECT_EQ(rig.monitor.last().gauge, GaugePresence::Unknown);
    EXPECT_FALSE(rig.monitor.last().level.has_value());
}

// uses-cert: stamp GOLD AB4A-A847-0E6A-B728
TEST(PowerMonitor, ReadsTheBusOncePerPeriod)
{
    MonitorRig rig;
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    const auto reads = rig.gaugeBus.calls().size();
    rig.bus.inject({.refusedRead = power::kRegStatus});
    EXPECT_TRUE(rig.monitor.poll(kStartMs + kExpectedPollMs - 1));
    EXPECT_EQ(rig.gaugeBus.calls().size(), reads);
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Ok);
    EXPECT_FALSE(rig.monitor.poll(kStartMs + kExpectedPollMs));
}

// uses-cert: stamp GOLD 0B75-ECD5-CB19-6E60
TEST(PowerMonitor, RepeatsTheErrorOfTheLastReadWithinThePeriod)
{
    MonitorRig rig;
    rig.bus.inject({.refusedRead = power::kRegStatus});
    EXPECT_FALSE(rig.monitor.poll(kStartMs));
    rig.bus.inject({});
    EXPECT_FALSE(rig.monitor.poll(kStartMs + 1));
}

// uses-cert: stamp GOLD CDA4-B250-5E6B-5FCB
TEST(PowerMonitor, DebouncesTheAlertOnEveryPoll)
{
    MonitorRig rig;
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    rig.pin.setInputLevel(core::PinLevel::Low);
    ASSERT_TRUE(rig.monitor.poll(kStartMs + 1).has_value());
    ASSERT_TRUE(rig.monitor.poll(
        kStartMs + 1 + power_test::kExpectedDebounceMs).has_value());
    EXPECT_EQ(rig.monitor.last().alert, AlertState::Active);
}

// uses-cert: stamp GOLD 6893-AFC0-6218-6DB7
TEST(PowerMonitor, ReportsALatchedOnlyFaultWithoutCallingItAFault)
{
    MonitorRig rig;
    rig.bus.inject({.latchedFault = power_test::kBatteryFaultByte});
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Ok);
    EXPECT_EQ(byteOf(rig.monitor.last().reading->status.faults.latched),
              power_test::kBatteryFaultByte);
    EXPECT_EQ(byteOf(rig.monitor.last().reading->status.faults.present), 0);
}

// uses-cert: stamp GOLD A6EB-E0C1-A435-0C09
TEST(PowerMonitor, ReadsTheFaultRegisterTwiceOnEveryRealPoll)
{
    MonitorRig rig;
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    ASSERT_TRUE(rig.monitor.poll(kStartMs + 1).has_value());
    ASSERT_TRUE(rig.monitor.poll(kStartMs + kExpectedPollMs).has_value());
    const auto faultReads =
        std::ranges::count(rig.bus.reads(), power::kRegFault);
    EXPECT_EQ(faultReads, 2 + 2);
}

// uses-cert: stamp GOLD 31BE-9089-E6A2-CFBB
TEST(PowerMonitor, ForgetsTheFaultBytesOfAChargerThatCannotBeRead)
{
    MonitorRig rig;
    rig.bus.setByte(power::kRegFault, power_test::kBatteryFaultByte);
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    rig.bus.inject({.refusedRead = power::kRegFault});
    EXPECT_FALSE(rig.monitor.poll(kStartMs + kExpectedPollMs));
    EXPECT_FALSE(rig.monitor.last().reading.has_value());
}

// uses-cert: stamp GOLD 37C0-2059-D164-B9B3
TEST(PowerMonitor, KeepsAnUndeclaredBatteryUncharged)
{
    MonitorRig rig;
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    EXPECT_EQ(rig.monitor.last().battery, power::BatteryFitted::No);
    EXPECT_EQ(rig.bus.byteAt(power::kRegPowerOnConfig)
                  & power_test::kExpectedChargeEnableBit,
              0);
}

// uses-cert: stamp GOLD 8AFB-D588-FEC6-EC57
TEST(PowerMonitor, FollowsANewDeclarationWithinAPeriod)
{
    MonitorRig rig;
    ASSERT_TRUE(rig.charger.configureSafeCharge(
        *power::ChargeLimit::make(power::kMaxCharge)));
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    rig.fitment.value = power::BatteryFitted::Yes;
    ASSERT_TRUE(rig.monitor.poll(kStartMs + kExpectedPollMs).has_value());
    EXPECT_EQ(rig.monitor.last().battery, power::BatteryFitted::Yes);
    EXPECT_EQ(rig.bus.byteAt(power::kRegPowerOnConfig),
              power_test::kChargingConfigByte);
}

// uses-cert: stamp GOLD AA83-3F5F-0E15-584E
TEST(PowerMonitor, ReportsAChargeThatCannotBeSet)
{
    MonitorRig rig;
    rig.bus.inject({.stuckWrite = power::kRegPowerOnConfig});
    const auto status = rig.monitor.poll(kStartMs);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Driver);
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Ok);
}

// uses-cert: stamp GOLD 93CB-3297-7A29-41E3
TEST(PowerMonitorObservers, AreToldEveryRealReadingAndNeverTheCache)
{
    MonitorRig rig;
    rig.addGauge();
    ReadingRecorder recorder;
    rig.monitor.observe({&recorder, &recorder});
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    ASSERT_TRUE(rig.monitor.poll(kStartMs + 1).has_value());
    ASSERT_EQ(recorder.charger.size(), 1U);
    ASSERT_EQ(recorder.gauge.size(), 1U);
    EXPECT_EQ(recorder.atMs, kStartMs);
    ASSERT_TRUE(rig.monitor.poll(kStartMs + kExpectedPollMs).has_value());
    EXPECT_EQ(recorder.charger.size(), 2U);
    EXPECT_EQ(recorder.atMs, kStartMs + kExpectedPollMs);
}

// uses-cert: stamp GOLD 652D-6EBC-714A-8AA8
TEST(PowerMonitorObservers, AreToldWhyAReadingFailed)
{
    MonitorRig rig;
    rig.addGauge();
    rig.gaugeWord(power::kRegVersion, {0, 0});
    rig.bus.inject({.refusedRead = power::kRegStatus});
    ReadingRecorder recorder;
    rig.monitor.observe({&recorder, &recorder});
    EXPECT_FALSE(rig.monitor.poll(kStartMs));
    ASSERT_FALSE(recorder.charger.at(0).has_value());
    EXPECT_EQ(recorder.charger.at(0).error(), PlatformError::Nack);
    ASSERT_FALSE(recorder.gauge.at(0).has_value());
    EXPECT_EQ(recorder.gauge.at(0).error(), PlatformError::WrongDevice);
}

// uses-cert: stamp GOLD 2651-26D2-3315-6ABC
TEST(PowerMonitorObservers, AreToldAfterTheChargeHasBeenSet)
{
    MonitorRig rig;
    ASSERT_TRUE(rig.charger.configureSafeCharge(
        *power::ChargeLimit::make(power::kMaxCharge)));
    rig.fitment.value = power::BatteryFitted::Yes;
    ChargeConfigWitness witness{rig.bus};
    rig.monitor.observe({&witness, nullptr});
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    EXPECT_EQ(witness.seen, power_test::kChargingConfigByte);
}

// uses-cert: stamp GOLD FA3F-CE5D-A790-8E74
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

// uses-cert: stamp GOLD E4EB-89E6-FB1C-5BCC
TEST(PowerMonitorReading, HasNoMeasurementWhileTheConversionRuns)
{
    MonitorRig rig;
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    ASSERT_TRUE(rig.monitor.poll(kStartMs + kExpectedPollMs).has_value());
    EXPECT_FALSE(rig.monitor.last().reading->measured.has_value());
}

// uses-cert: stamp GOLD E542-9B2C-2661-5377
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

// uses-cert: stamp GOLD 1CD6-60F0-4B87-A04C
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

// uses-cert: stamp GOLD 8C1B-38E4-E783-2EB6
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

// uses-cert: stamp GOLD 5A5D-AAE6-4F30-AD5B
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

// uses-cert: stamp GOLD 4498-2946-1003-A1E7
TEST(PowerMonitorReading, DoesNotReadAConversionThatDidNotStart)
{
    MonitorRig rig;
    rig.bus.inject({.stuckWrite = power::kRegAdcControl});
    measure(rig, kOnUsb);
    EXPECT_FALSE(rig.monitor.last().reading->measured.has_value());
}

// uses-cert: stamp GOLD 75FF-F75D-7781-E415
TEST(PowerMonitorReading, DropsTheAdcBelowSysMinWithoutUsb)
{
    MonitorRig rig;
    rig.addGauge();
    rig.gaugeWord(power::kRegVcell, {power_test::kLowVcellHighByte,
                                     power_test::kLowVcellLowByte});
    measure(rig, kBatteryOnly);
    EXPECT_FALSE(rig.monitor.last().reading->measured.has_value());
}

// uses-cert: stamp GOLD C4C5-6AEA-AF31-5ED3
TEST(PowerMonitorReading, KeepsTheChargerWithoutAGauge)
{
    MonitorRig rig;
    measure(rig, kBatteryOnly);
    EXPECT_EQ(rig.monitor.last().gauge, GaugePresence::Absent);
    EXPECT_FALSE(rig.monitor.last().level.has_value());
    EXPECT_TRUE(rig.monitor.last().reading->measured.has_value());
}

// uses-cert: stamp GOLD DE74-B736-3D11-F07D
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

// uses-cert: stamp GOLD 94BF-B0AC-2EEE-72C3
TEST(PowerMonitor, ChargesNothingWhileTheChargerCannotBeRead)
{
    MonitorRig rig;
    ASSERT_TRUE(rig.charger.configureSafeCharge(
        *power::ChargeLimit::make(power::kMaxCharge)));
    rig.fitment.value = power::BatteryFitted::Yes;
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    ASSERT_EQ(rig.bus.byteAt(power::kRegPowerOnConfig),
              power_test::kChargingConfigByte);
    rig.bus.inject({.refusedRead = power::kRegFault});
    EXPECT_FALSE(rig.monitor.poll(kStartMs + kExpectedPollMs).has_value());
    EXPECT_NE(rig.bus.byteAt(power::kRegPowerOnConfig),
              power_test::kChargingConfigByte);
    EXPECT_EQ(rig.keeper.decision().reason, power::ChargeHoldReason::Fault);
}
