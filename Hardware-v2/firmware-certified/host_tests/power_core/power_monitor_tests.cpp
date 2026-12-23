// uses-cert: stamp-file GOLD 8D27-CC73-229A-C097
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

// uses-cert: stamp GOLD C2A1-E99A-FAD5-6028
TEST(PowerMonitor, ReportsAChargerFault)
{
    MonitorRig rig;
    rig.addGauge();
    rig.bus.setByte(power::kRegFault, power_test::kBatteryFaultByte);
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Fault);
    EXPECT_EQ(byteOf(rig.monitor.last().chargerFaults->present),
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

// uses-cert: stamp GOLD EB6E-BF0D-478F-8DF0
TEST(PowerMonitor, ReportsALatchedOnlyFaultWithoutCallingItAFault)
{
    MonitorRig rig;
    rig.bus.inject({.latchedFault = power_test::kBatteryFaultByte});
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Ok);
    EXPECT_EQ(byteOf(rig.monitor.last().chargerFaults->latched),
              power_test::kBatteryFaultByte);
    EXPECT_EQ(byteOf(rig.monitor.last().chargerFaults->present), 0);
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

// uses-cert: stamp GOLD F01A-53CB-1D3C-A838
TEST(PowerMonitor, ForgetsTheFaultBytesOfAChargerThatCannotBeRead)
{
    MonitorRig rig;
    rig.bus.setByte(power::kRegFault, power_test::kBatteryFaultByte);
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    rig.bus.inject({.refusedRead = power::kRegFault});
    EXPECT_FALSE(rig.monitor.poll(kStartMs + kExpectedPollMs));
    EXPECT_FALSE(rig.monitor.last().chargerFaults.has_value());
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

// uses-cert: stamp GOLD 7948-89EC-4AB0-1B60
TEST(PowerMonitor, KeepsTheInputSourceOnlyWhileTheChargerIsRead)
{
    MonitorRig rig;
    rig.bus.setByte(power::kRegStatus, power_test::kUsbHostStatusByte);
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    EXPECT_EQ(rig.monitor.last().source, power::InputSource::UsbHost);
    rig.bus.inject({.refusedRead = power::kRegStatus});
    EXPECT_FALSE(rig.monitor.poll(kStartMs + kExpectedPollMs).has_value());
    EXPECT_EQ(rig.monitor.last().source, power::InputSource::Unknown);
}
