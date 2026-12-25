// uses-cert: stamp-file GOLD 815D-1802-EE6C-728B
/// @file
/// Host tests of the sampler: one sample a minute of the round of the power
/// monitor.

#include <gtest/gtest.h>

#include "electrical_samples.hpp"
#include "power/history_sampler.hpp"
#include "power/status_fanout.hpp"

namespace {

using power::ElectricalHistory;
using power::SampleFlag;
using power::UptimeMinute;
using power_test::SamplerRig;

/// The latest sample of the rig.
// uses-cert: stamp GOLD D684-8541-472A-19E7
power::ElectricalSample latestOf(const SamplerRig& rig)
{
    return rig.cell.read([](const ElectricalHistory& history) {
        return *history.latest();
    });
}

}  // namespace

// uses-cert: stamp GOLD 66D1-98B4-9B3B-B31A
TEST(HistorySampler, TakesOneSampleAMinute)
{
    SamplerRig rig;
    rig.roundAt(0);
    rig.roundAt(power_test::kRoundMs);
    rig.roundAt(power_test::kMinuteMs - 1);
    EXPECT_EQ(rig.size(), 1U);
    rig.roundAt(power_test::kMinuteMs);
    EXPECT_EQ(rig.size(), 2U);
}

// uses-cert: stamp GOLD 6666-59F9-F98A-45AB
TEST(HistorySampler, DoesNotDuplicateAfterAJumpOfTheClock)
{
    SamplerRig rig;
    rig.roundAt(0);
    rig.roundAt(power_test::kJumpMinutes * power_test::kMinuteMs);
    rig.roundAt(power_test::kJumpMinutes * power_test::kMinuteMs + 1);
    ASSERT_EQ(rig.size(), 2U);
    EXPECT_EQ(rig.cell.read([](const ElectricalHistory& history) {
        return history.minuteAt(1);
    }),
              UptimeMinute{power_test::kJumpMinutes});
}

// uses-cert: stamp GOLD 198D-265C-ADB1-9ACB
TEST(HistorySampler, KeepsTheGaugeTheChargerAndTheLoads)
{
    SamplerRig rig;
    rig.status = power_test::onBattery(power_test::kHalfCharge);
    rig.loads.now = {power::AnalogState::On, power::ListeningState::Listening};
    rig.roundAt(0);
    const power::ElectricalSample sample = latestOf(rig);
    EXPECT_EQ(sample.gauge.charge.value(), power_test::kHalfCharge);
    EXPECT_EQ(sample.gauge.cell.get().value(), power_test::kCellMv);
    EXPECT_EQ(sample.gauge.rate.value(), power_test::kDrainRate);
    EXPECT_EQ(sample.adc.system.get().value(), power_test::kSystemMv);
    EXPECT_TRUE(sample.flags.has(SampleFlag::Gauge));
    EXPECT_TRUE(sample.flags.has(SampleFlag::Rate));
    EXPECT_TRUE(sample.flags.has(SampleFlag::Adc));
    EXPECT_TRUE(sample.flags.has(SampleFlag::VbusRead));
    EXPECT_FALSE(sample.flags.has(SampleFlag::VbusPresent));
    EXPECT_TRUE(sample.flags.has(SampleFlag::AnalogOn));
    EXPECT_TRUE(sample.flags.has(SampleFlag::Listening));
}

// uses-cert: stamp GOLD 026F-11F7-8C36-1CCB
TEST(HistorySampler, SetsNoBitForWhatWasNotRead)
{
    SamplerRig rig;
    rig.roundAt(0);
    const power::ElectricalSample sample = latestOf(rig);
    for (const SampleFlag flag :
         {SampleFlag::Gauge, SampleFlag::Rate, SampleFlag::Adc,
          SampleFlag::VbusRead, SampleFlag::AnalogOn}) {
        EXPECT_FALSE(sample.flags.has(flag));
    }
}

// uses-cert: stamp GOLD 1E88-6DEE-C4DE-7A5B
TEST(HistorySampler, MarksAnInputPluggedBetweenTwoSamples)
{
    SamplerRig rig;
    rig.status = power_test::onBattery(power_test::kHalfCharge);
    rig.roundAt(0);
    rig.status = power_test::onUsb(power_test::kHalfCharge);
    rig.roundAt(power_test::kRoundMs);
    EXPECT_EQ(rig.size(), 1U);
    EXPECT_TRUE(latestOf(rig).flags.has(SampleFlag::VbusPresent));
}

// uses-cert: stamp GOLD FDEC-3A1A-C760-DA91
TEST(StatusFanout, TellsBothObserversTheRound)
{
    SamplerRig first;
    SamplerRig second;
    power::StatusFanout both{first.sampler, second.sampler};
    both.onRound({}, {});
    EXPECT_EQ(first.size(), 1U);
    EXPECT_EQ(second.size(), 1U);
}
