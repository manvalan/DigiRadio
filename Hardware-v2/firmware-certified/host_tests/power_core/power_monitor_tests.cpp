// uses-cert: stamp-file GOLD F07B-6A9E-23D9-B80C
/// @file
/// Host tests of the periodic power status.

#include <algorithm>

#include <gtest/gtest.h>

#include "fake_gpio_pin.hpp"
#include "fake_i2c_bus.hpp"
#include "platform/board_constants.hpp"
#include "power/bq25896_registers.hpp"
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
using power::GaugeHealth;
using power_test::kExpectedPollMs;
using power_test::kStartMs;

/// A monitor over a fake charger, gauge and alert line.
// uses-cert: stamp GOLD 2A2B-C6DC-CEC1-117B
struct MonitorRig {
    // uses-cert: stamp GOLD B6E2-D9DA-18F0-27AB
    MonitorRig() { pin.setInputLevel(1); }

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
    // uses-cert: stamp GOLD 2B97-A28F-0967-D528
    void gaugeWord(std::uint8_t reg, std::vector<std::uint8_t> bytes)
    {
        gaugeBus.setRegister(
            platform::kAddrMax17048, reg, std::move(bytes));
    }

    power_test::RecordingI2cBus bus;
    platform_test::FakeI2cBus gaugeBus;
    platform_test::FakeGpioPin pin;
    power::Bq25896 charger{bus};
    power::Max17048 gauge{gaugeBus};
    power::PowerAlert alert{pin};
    power::PowerMonitor monitor{charger, gauge, alert};
};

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

}  // namespace

// uses-cert: stamp GOLD 7E13-2E53-1090-A545
TEST(PowerMonitor, KnowsNothingBeforeTheFirstPoll)
{
    MonitorRig rig;
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Unknown);
    EXPECT_EQ(rig.monitor.last().gauge, GaugeHealth::Unknown);
    EXPECT_EQ(rig.monitor.last().alert, AlertState::Unknown);
    EXPECT_EQ(power::kPowerPollMs, kExpectedPollMs);
}

// uses-cert: stamp GOLD A028-B3BE-4C01-DF58
TEST(PowerMonitor, ReportsAHealthyBoard)
{
    MonitorRig rig;
    rig.addGauge();
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Ok);
    EXPECT_EQ(rig.monitor.last().gauge, GaugeHealth::Present);
    EXPECT_EQ(rig.monitor.last().level.millivolts,
              power_test::kExpectedCellMv);
    EXPECT_EQ(rig.monitor.last().alert, AlertState::Idle);
}

// uses-cert: stamp GOLD 434C-79AF-9F89-7251
TEST(PowerMonitor, ReportsAChargerFault)
{
    MonitorRig rig;
    rig.addGauge();
    rig.bus.setByte(power::kRegFault, power_test::kBatteryFaultByte);
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Fault);
    EXPECT_EQ(rig.monitor.last().chargerFaults.current,
              power_test::kBatteryFaultByte);
}

// uses-cert: stamp GOLD 80A0-B493-B99C-F3C0
TEST(PowerMonitor, DoesNotKnowAChargerThatCannotBeRead)
{
    MonitorRig rig;
    rig.addGauge();
    rig.bus.inject({.refusedRead = power::kRegStatus});
    const auto status = rig.monitor.poll(kStartMs);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Nack);
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Unknown);
    EXPECT_EQ(rig.monitor.last().gauge, GaugeHealth::Present);
}

// uses-cert: stamp GOLD CA22-B04A-941C-40C4
TEST(PowerMonitor, ReportsAnAbsentGauge)
{
    MonitorRig rig;
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    EXPECT_EQ(rig.monitor.last().gauge, GaugeHealth::Absent);
}

// uses-cert: stamp GOLD 33D2-9D35-6005-7685
TEST(PowerMonitor, DoesNotKnowAGaugeThatTimesOut)
{
    MonitorRig rig;
    rig.addGauge();
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    rig.gaugeBus.failNext(PlatformError::Timeout);
    const auto status = rig.monitor.poll(kStartMs + kExpectedPollMs);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Timeout);
    EXPECT_EQ(rig.monitor.last().gauge, GaugeHealth::Unknown);
    EXPECT_EQ(rig.monitor.last().level.millivolts, 0U);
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

// uses-cert: stamp GOLD F6BB-BFAF-B6C0-6E93
TEST(PowerMonitor, DebouncesTheAlertOnEveryPoll)
{
    MonitorRig rig;
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    rig.pin.setInputLevel(0);
    ASSERT_TRUE(rig.monitor.poll(kStartMs + 1).has_value());
    ASSERT_TRUE(rig.monitor.poll(
        kStartMs + 1 + power::kAlertDebounceMs).has_value());
    EXPECT_EQ(rig.monitor.last().alert, AlertState::Active);
}

// uses-cert: stamp GOLD 22B8-17A3-306C-24C1
TEST(PowerMonitor, ReportsALatchedOnlyFaultWithoutCallingItAFault)
{
    MonitorRig rig;
    rig.bus.inject({.latchedFault = power_test::kBatteryFaultByte});
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    EXPECT_EQ(rig.monitor.last().charger, ChargerHealth::Ok);
    EXPECT_EQ(rig.monitor.last().chargerFaults.latched,
              power_test::kBatteryFaultByte);
    EXPECT_EQ(rig.monitor.last().chargerFaults.current, 0);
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

// uses-cert: stamp GOLD 9283-A15C-9A23-09A4
TEST(PowerMonitor, ForgetsTheFaultBytesOfAChargerThatCannotBeRead)
{
    MonitorRig rig;
    rig.bus.setByte(power::kRegFault, power_test::kBatteryFaultByte);
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    rig.bus.inject({.refusedRead = power::kRegFault});
    EXPECT_FALSE(rig.monitor.poll(kStartMs + kExpectedPollMs));
    EXPECT_EQ(rig.monitor.last().chargerFaults.current, 0);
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
