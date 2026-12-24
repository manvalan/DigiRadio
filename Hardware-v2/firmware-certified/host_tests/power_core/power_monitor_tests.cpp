// uses-cert: stamp-file GOLD F18E-46BF-4B00-C6F4
/// @file
/// Host tests of the periodic power status.

#include <algorithm>

#include <gtest/gtest.h>

#include "monitor_rig.hpp"
#include "power/bq25896_registers.hpp"
#include "power/max17048_registers.hpp"
#include "power/power_constants.hpp"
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
using power_test::MonitorRig;

/// The byte of one answer of REG0C.
// uses-cert: stamp GOLD 9AF4-8CD9-6ED1-6471
std::uint8_t byteOf(power::FaultSet faults)
{
    return faults.raw().value();
}

/// Keeps every reading the monitor hands to its observers.
// uses-cert: stamp GOLD A94D-3D4C-CDB5-9131
class ReadingRecorder final : public power::IChargerObserver,
                              public power::IGaugeObserver {
public:
    /// Charger readings, oldest first.
    std::vector<platform::PlatformResult<power::ChargerStatus>> charger;
    /// Gauge readings, oldest first.
    std::vector<platform::PlatformResult<power::GaugeReading>> gauge;
    /// Clock reading of the latest one.
    std::uint32_t atMs = 0;

    // uses-cert: stamp GOLD 3232-211B-4FF4-D0F3
    void onStatus(
        const platform::PlatformResult<power::ChargerStatus>& status,
        std::uint32_t nowMs) override
    {
        charger.push_back(status);
        atMs = nowMs;
    }

    // uses-cert: stamp GOLD 90B3-EAB6-F3F2-D4E6
    void onReading(
        const platform::PlatformResult<power::GaugeReading>& reading,
        std::uint32_t nowMs) override
    {
        gauge.push_back(reading);
        atMs = nowMs;
    }
};

/// Notes REG01 as it is when the monitor hands over a charger reading.
// uses-cert: stamp GOLD F433-7985-4F0C-BE6A
class ChargeConfigWitness final : public power::IChargerObserver {
public:
    /// What REG01 held at the latest notification.
    std::optional<std::uint8_t> seen;

    /// Looks at the registers behind the bus.
    // uses-cert: stamp GOLD 3FA7-BAE7-E3DB-8C65
    explicit ChargeConfigWitness(power_test::RecordingI2cBus& bus) noexcept
        : bus_{bus}
    {
    }

    // uses-cert: stamp GOLD 452E-8882-9937-B437
    void onStatus(const platform::PlatformResult<power::ChargerStatus>&,
                  std::uint32_t) override
    {
        seen = bus_.byteAt(power::kRegPowerOnConfig);
    }

private:
    power_test::RecordingI2cBus& bus_;
};

}  // namespace

// uses-cert: stamp GOLD 3380-F895-6FE5-E28B
TEST(PowerMonitor, KnowsNothingBeforeTheFirstPoll)
{
    MonitorRig rig;
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Unknown);
    EXPECT_EQ(rig.monitor.last().gauge, GaugePresence::Unknown);
    EXPECT_EQ(rig.monitor.last().alert, AlertState::Unknown);
    EXPECT_EQ(power::kPowerPoll.value(), kExpectedPollMs);
}

// uses-cert: stamp GOLD 0E8D-060F-6AC1-F055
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

// uses-cert: stamp GOLD E0FB-E0E2-CADC-DEA9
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

// uses-cert: stamp GOLD 5038-29C5-CEA3-25BC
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

// uses-cert: stamp GOLD C4E9-AFB3-F5E1-1328
TEST(PowerMonitor, ReportsAnAbsentGauge)
{
    MonitorRig rig;
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    EXPECT_EQ(rig.monitor.last().gauge, GaugePresence::Absent);
}

// uses-cert: stamp GOLD F1D4-A409-89CE-8487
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

// uses-cert: stamp GOLD E37F-360B-2D29-EA4E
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

// uses-cert: stamp GOLD 9213-27A7-00C0-A3D0
TEST(PowerMonitor, RepeatsTheErrorOfTheLastReadWithinThePeriod)
{
    MonitorRig rig;
    rig.bus.inject({.refusedRead = power::kRegStatus});
    EXPECT_FALSE(rig.monitor.poll(kStartMs));
    rig.bus.inject({});
    EXPECT_FALSE(rig.monitor.poll(kStartMs + 1));
}

// uses-cert: stamp GOLD CCA2-3737-705C-6156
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

// uses-cert: stamp GOLD F9F7-1879-8F3B-2661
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

// uses-cert: stamp GOLD 235C-2C1F-82CB-E27A
TEST(PowerMonitor, ReadsTheFaultRegisterTwiceOnEveryRealPoll)
{
    MonitorRig rig;
    const auto atStart = std::ranges::count(rig.bus.reads(), power::kRegFault);
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    ASSERT_TRUE(rig.monitor.poll(kStartMs + 1).has_value());
    ASSERT_TRUE(rig.monitor.poll(kStartMs + kExpectedPollMs).has_value());
    const auto faultReads =
        std::ranges::count(rig.bus.reads(), power::kRegFault) - atStart;
    EXPECT_EQ(faultReads, 2 + 2);
}

// uses-cert: stamp GOLD 8ADB-973A-F802-5276
TEST(PowerMonitor, ForgetsTheFaultBytesOfAChargerThatCannotBeRead)
{
    MonitorRig rig;
    rig.bus.setByte(power::kRegFault, power_test::kBatteryFaultByte);
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    rig.bus.inject({.refusedRead = power::kRegFault});
    EXPECT_FALSE(rig.monitor.poll(kStartMs + kExpectedPollMs));
    EXPECT_FALSE(rig.monitor.last().reading.has_value());
}

// uses-cert: stamp GOLD 3EFE-8B5C-C182-D37B
TEST(PowerMonitor, KeepsAnUndeclaredBatteryUncharged)
{
    MonitorRig rig;
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    EXPECT_EQ(rig.monitor.last().battery, power::BatteryFitted::No);
    EXPECT_EQ(rig.bus.byteAt(power::kRegPowerOnConfig)
                  & power_test::kExpectedChargeEnableBit,
              0);
}

// uses-cert: stamp GOLD 6465-90FC-63CE-A58B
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

// uses-cert: stamp GOLD 2A44-3476-CFA7-1925
TEST(PowerMonitor, ReportsAChargeThatCannotBeSet)
{
    MonitorRig rig;
    // The chip lost its configuration and charges; REG03 no longer takes
    // writes, so neither the new start-up nor the charge off can stick.
    rig.bus.setByte(power::kRegPowerOnConfig, power_test::kResetConfigByte);
    rig.bus.inject({.stuckWrite = power::kRegPowerOnConfig});
    const auto status = rig.monitor.poll(kStartMs);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Driver);
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Ok);
}

// uses-cert: stamp GOLD 34EA-2D7A-2603-B055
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

// uses-cert: stamp GOLD 9AC6-2C20-09F1-CFA4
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

// uses-cert: stamp GOLD BF12-5CD0-B9AC-1B7D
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

// uses-cert: stamp GOLD 28E6-6F56-84DD-2277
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
