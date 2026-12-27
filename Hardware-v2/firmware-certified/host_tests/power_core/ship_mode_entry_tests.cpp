// uses-cert: stamp-file GOLD 0BB2-B205-BF26-8373
/// @file
/// Host tests of the sequence of the battery shutdown.

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

#include "power/power_constants.hpp"
#include "power/ship_mode_constants.hpp"
#include "power/ship_mode_entry.hpp"
#include "power_core_test_constants.hpp"
#include "ship_fakes.hpp"

namespace {

using power::ShipState;
using power::ShipStep;
using power::VbusPresence;
using Ms = core::Delay<core::ms>;
using Instant = core::Instant<core::ms>;
using Calls = std::vector<std::string>;

/// The first round of these tests: past the trial gate.
const Instant kFirst{power::kShipTrialGate};
/// One round of the services loop.
constexpr Ms kRound = power::kPowerPoll;
/// Long after anything the sequence waits for.
constexpr Ms kLong = power::kShipAfterCritical + power::kShipWait +
    power::kShipWait;

/// The sequence over fakes that log every call in one list.
// uses-cert: stamp GOLD E812-470B-2BCE-6EA1
struct ShipRig {
    Calls log;
    power_test::FakeShipControl charger{log};
    power_test::FakeShutdownTrace trace{log};
    power::BatteryLatch battery;
    power_test::FakeUpdate update;
    power_test::FakeImageTrial trial;
    power::ShipModeEntry entry{{charger, trace}, {battery, update, trial}};

    /// Rounds kRound apart from kFirst, both ends included.
    // uses-cert: stamp GOLD F0A4-99B9-95D1-B5A0
    void run(Ms from, Ms to)
    {
        for (Ms time = from; time <= to; time = time + kRound) {
            entry.step(kFirst + time);
        }
    }

    /// Rounds from kFirst with a critical battery up to the cut; the time
    /// of the last one.
    // uses-cert: stamp GOLD 06A3-8715-356D-82B9
    Ms untilWaiting()
    {
        battery.note(power::BatteryState::Critical);
        Ms last{0};
        for (Ms time{0}; entry.state() != ShipState::Waiting && time <= kLong;
             time = time + kRound) {
            entry.step(kFirst + time);
            last = time;
        }
        return last;
    }

    /// How many times the log holds the call.
    // uses-cert: stamp GOLD 457B-20FE-D036-3224
    [[nodiscard]] long count(const std::string& call) const
    {
        return std::ranges::count(log, call);
    }
};

/// Whether the log holds any write to the charger.
// uses-cert: stamp GOLD 3FFB-D97E-E5D2-0B98
bool wroteTheCharger(const ShipRig& rig)
{
    return rig.count("delay") + rig.count("disable") +
        rig.count("immediate") + rig.count("enable") > 0;
}

// uses-cert: stamp GOLD C2EF-5BF1-5B49-A3FD
TEST(ShipModeEntry, StaysIdleWithoutACriticalBattery)
{
    ShipRig rig;
    rig.run(Ms{0}, kLong);
    EXPECT_EQ(rig.entry.state(), ShipState::Idle);
    EXPECT_TRUE(rig.log.empty());
}

// uses-cert: stamp GOLD B402-9A63-5CB7-EDE8
TEST(ShipModeEntry, StaysIdleWithVbus)
{
    ShipRig rig;
    rig.battery.note(power::BatteryState::Critical);
    rig.charger.input = VbusPresence::Present;
    rig.run(Ms{0}, kLong);
    EXPECT_EQ(rig.entry.state(), ShipState::Idle);
    EXPECT_EQ(rig.count("trace"), 0);
    EXPECT_FALSE(wroteTheCharger(rig));
}

// uses-cert: stamp GOLD D20A-4BA1-6B0E-558E
TEST(ShipModeEntry, StaysIdleForAMinuteOfCriticalBattery)
{
    ShipRig rig;
    rig.battery.note(power::BatteryState::Critical);
    rig.run(Ms{0}, power::kShipAfterCritical - kRound);
    EXPECT_EQ(rig.entry.state(), ShipState::Idle);
    EXPECT_EQ(rig.count("input"), 0);
}

// uses-cert: stamp GOLD 4F67-B58B-3053-0536
TEST(ShipModeEntry, StaysIdleDuringAnUpdate)
{
    ShipRig rig;
    rig.update.receiving = true;
    rig.battery.note(power::BatteryState::Critical);
    rig.run(Ms{0}, kLong);
    EXPECT_EQ(rig.entry.state(), ShipState::Idle);
    EXPECT_EQ(rig.count("trace"), 0);
}

// uses-cert: stamp GOLD C53E-FE64-C948-1EAC
TEST(ShipModeEntry, StaysIdleInTheFirstMinutesOfATrial)
{
    ShipRig rig;
    rig.trial.trial = true;
    rig.battery.note(power::BatteryState::Critical);
    for (Ms time{0}; time < power::kShipTrialGate; time = time + kRound) {
        rig.entry.step(Instant{time});
    }
    EXPECT_EQ(rig.entry.state(), ShipState::Idle);
    EXPECT_EQ(rig.count("trace"), 0);
}

// uses-cert: stamp GOLD 4F83-BF0F-0536-468D
TEST(ShipModeEntry, GoesOnWithATrialPastTheGate)
{
    ShipRig rig;
    rig.trial.trial = true;
    static_cast<void>(rig.untilWaiting());
    EXPECT_EQ(rig.entry.state(), ShipState::Waiting);
}

// uses-cert: stamp GOLD DC0A-4075-A04E-F484
TEST(ShipModeEntry, StaysIdleWhenTheSecondReadingSeesVbus)
{
    ShipRig rig;
    rig.battery.note(power::BatteryState::Critical);
    rig.run(Ms{0}, power::kShipAfterCritical);
    rig.charger.input = VbusPresence::Present;
    rig.run(power::kShipAfterCritical + kRound, kLong);
    EXPECT_EQ(rig.entry.state(), ShipState::Idle);
    EXPECT_EQ(rig.count("trace"), 0);
}

// uses-cert: stamp GOLD 444D-7B63-E884-0BE5
TEST(ShipModeEntry, ACriticalStateThatEndsStartsTheMinuteAgain)
{
    ShipRig rig;
    rig.battery.note(power::BatteryState::Critical);
    rig.run(Ms{0}, power::kShipAfterCritical - kRound);
    rig.battery.note(power::BatteryState::Low);
    rig.run(power::kShipAfterCritical, power::kShipAfterCritical);
    rig.battery.note(power::BatteryState::Critical);
    const Ms from = power::kShipAfterCritical + kRound;
    rig.run(from, from + power::kShipAfterCritical - kRound);
    EXPECT_EQ(rig.count("input"), 0);
}

// uses-cert: stamp GOLD C25E-9F42-E39B-9CED
TEST(ShipModeEntry, NeedsTwoAbsentReadingsASecondApart)
{
    ShipRig rig;
    rig.battery.note(power::BatteryState::Critical);
    rig.run(Ms{0}, power::kShipAfterCritical);
    EXPECT_EQ(rig.count("input"), 1);
    EXPECT_EQ(rig.count("trace"), 0);
    EXPECT_EQ(rig.entry.state(), ShipState::Idle);
}

// uses-cert: stamp GOLD DB38-6766-A5D4-225A
TEST(ShipModeEntry, WritesTheTraceThriceOverAThousandRoundsAfterACancel)
{
    ShipRig rig;
    const Ms last = rig.untilWaiting();
    rig.charger.input = VbusPresence::Present;
    const Ms end = last + kRound * power_test::kThousandRounds;
    rig.run(last + kRound, end);
    EXPECT_EQ(rig.entry.state(), ShipState::Cancelled);
    EXPECT_EQ(rig.count("trace"), power_test::kTracesPerShutdown);
}

// uses-cert: stamp GOLD ED75-CD85-9C35-D3C7
TEST(ShipModeEntry, TracesOnceBeforeTheCharger)
{
    ShipRig rig;
    static_cast<void>(rig.untilWaiting());
    const auto traced = std::ranges::find(rig.log, "trace");
    const auto delayed = std::ranges::find(rig.log, "delay");
    ASSERT_NE(traced, rig.log.end());
    EXPECT_LT(traced, delayed);
    EXPECT_EQ(std::count(rig.log.begin(), delayed, "trace"), 1);
    EXPECT_EQ(rig.trace.written.front().state, ShipState::Delaying);
}

// uses-cert: stamp GOLD 654A-A6FC-2815-A2D9
TEST(ShipModeEntry, RereadsVbusBeforeEachStep)
{
    ShipRig rig;
    static_cast<void>(rig.untilWaiting());
    const Calls expected{"input", "input", "trace", "input", "delay",
                         "input", "disable", "trace"};
    EXPECT_EQ(rig.log, expected);
}

// uses-cert: stamp GOLD 434C-C892-B8C4-CB12
TEST(ShipModeEntry, CancelsAtVbusBeforeTheCut)
{
    ShipRig rig;
    rig.battery.note(power::BatteryState::Critical);
    rig.run(Ms{0}, power::kShipAfterCritical + kRound);
    ASSERT_EQ(rig.entry.state(), ShipState::Delaying);
    rig.charger.input = VbusPresence::Present;
    rig.run(power::kShipAfterCritical + kRound + kRound, kLong);
    EXPECT_EQ(rig.entry.state(), ShipState::Cancelled);
    EXPECT_FALSE(wroteTheCharger(rig));
}

// uses-cert: stamp GOLD 599C-D79A-9897-E934
TEST(ShipModeEntry, CancelsWithBatfetBackOn)
{
    ShipRig rig;
    const Ms last = rig.untilWaiting();
    rig.charger.input = VbusPresence::Present;
    rig.run(last + kRound, last + kRound);
    EXPECT_EQ(rig.entry.state(), ShipState::Cancelled);
    EXPECT_EQ(rig.count("enable"), 1);
    EXPECT_EQ(rig.count("trace"), power_test::kTracesPerShutdown);
    EXPECT_EQ(rig.trace.written.back().step, ShipStep::Cancel);
    EXPECT_EQ(rig.trace.written.back().vbus, VbusPresence::Present);
}

// uses-cert: stamp GOLD 0956-5AA0-BE86-0BCF
TEST(ShipModeEntry, RetriesOnceImmediate)
{
    ShipRig rig;
    const Ms last = rig.untilWaiting();
    rig.run(last + kRound, last + power::kShipWait);
    EXPECT_EQ(rig.count("immediate"), 0);
    rig.run(last + power::kShipWait + kRound,
            last + power::kShipWait + kRound + kRound);
    EXPECT_EQ(rig.count("immediate"), 1);
    EXPECT_EQ(rig.count("disable"), 2);
    EXPECT_EQ(rig.entry.state(), ShipState::Retrying);
}

// uses-cert: stamp GOLD 69E7-8806-7991-1BF0
TEST(ShipModeEntry, IsRefusedWhenTheBoardOutlivesTheRetry)
{
    ShipRig rig;
    const Ms last = rig.untilWaiting();
    rig.run(last + kRound, last + kLong);
    EXPECT_EQ(rig.entry.state(), ShipState::Refused);
    EXPECT_EQ(rig.count("immediate"), 1);
    EXPECT_EQ(rig.trace.written.back().step, ShipStep::Retry);
}

// uses-cert: stamp GOLD 9A6A-1A91-4803-6F9E
TEST(ShipModeEntry, WritesTheTraceAtMostThriceOverAThousandRounds)
{
    ShipRig rig;
    const Ms last = rig.untilWaiting();
    const Ms end = last + kRound * power_test::kThousandRounds;
    rig.run(last + kRound, end);
    EXPECT_EQ(rig.entry.state(), ShipState::Refused);
    EXPECT_EQ(rig.count("trace"), power_test::kTracesPerShutdown);
}

// uses-cert: stamp GOLD 9448-4DC6-27B6-14F4
TEST(ShipModeEntry, AFailedDelayIsRefusedWithoutTheCut)
{
    ShipRig rig;
    rig.charger.delayRefused = true;
    rig.battery.note(power::BatteryState::Critical);
    rig.run(Ms{0}, kLong);
    EXPECT_EQ(rig.entry.state(), ShipState::Refused);
    EXPECT_EQ(rig.count("disable"), 0);
    EXPECT_EQ(rig.trace.written.back().step, ShipStep::Delay);
}

// uses-cert: stamp GOLD 7AA8-88F3-B8AA-7B90
TEST(ShipModeEntry, VbusEndsARefusal)
{
    ShipRig rig;
    rig.charger.delayRefused = true;
    rig.battery.note(power::BatteryState::Critical);
    rig.run(Ms{0}, kLong);
    ASSERT_EQ(rig.entry.state(), ShipState::Refused);
    rig.charger.input = VbusPresence::Present;
    rig.run(kLong + kRound, kLong + kRound);
    EXPECT_EQ(rig.entry.state(), ShipState::Idle);
}

// uses-cert: stamp GOLD A779-54EE-8B6B-3FA4
TEST(ShipModeEntry, ABrokenChargerIsRefusedWithoutWrites)
{
    ShipRig rig;
    rig.battery.note(power::BatteryState::Critical);
    rig.run(Ms{0}, power::kShipAfterCritical);
    rig.charger.broken = true;
    rig.run(power::kShipAfterCritical + kRound, kLong);
    EXPECT_EQ(rig.entry.state(), ShipState::Idle);
    EXPECT_FALSE(wroteTheCharger(rig));
}

/// A cut that ends the board leaves its proof: REG09 read again after it.
// uses-cert: stamp GOLD 875D-DFB7-ACBB-8443
TEST(ShipModeEntry, TracesTheCutWithRegisterNineReadAgain)
{
    ShipRig rig;
    rig.charger.bits = power::ShipBits{power_test::kReg09Cut};
    static_cast<void>(rig.untilWaiting());
    const auto cut = std::ranges::find(rig.log, "disable");
    ASSERT_NE(cut, rig.log.end());
    EXPECT_EQ(std::count(cut, rig.log.end(), "trace"), 1);
    const auto& last = rig.trace.written.back();
    EXPECT_EQ(last.state, ShipState::Waiting);
    EXPECT_EQ(last.step, ShipStep::Wait);
    EXPECT_EQ(last.after, power::ShipBits{power_test::kReg09Cut});
}

/// An unread REG09 is never presumed cut.
// uses-cert: stamp GOLD CC71-6FEA-682D-DE73
TEST(ShipModeEntry, AnUnreadRegisterNineKeepsTheBitsOfBefore)
{
    ShipRig rig;
    rig.battery.note(power::BatteryState::Critical);
    rig.run(Ms{0}, power::kShipAfterCritical + kRound);
    ASSERT_EQ(rig.entry.state(), ShipState::Delaying);
    rig.charger.bits = power::ShipBits{power_test::kReg09Cut};
    rig.charger.bitsUnread = true;
    static_cast<void>(rig.untilWaiting());
    const auto& last = rig.trace.written.back();
    EXPECT_EQ(last.state, ShipState::Waiting);
    EXPECT_EQ(last.after, rig.trace.written.front().before);
}

/// A store that refuses every write neither delays nor stops the cut and
/// the retry.
// uses-cert: stamp GOLD 2B93-6446-5DFB-AF14
TEST(ShipModeEntry, ARefusedTraceChangesNoTiming)
{
    ShipRig writing;
    ShipRig refusing;
    refusing.trace.refused = true;
    const Ms cut = writing.untilWaiting();
    EXPECT_EQ(refusing.untilWaiting(), cut);
    const Ms retry = cut + power::kShipWait + kRound;
    writing.run(cut + kRound, retry);
    refusing.run(cut + kRound, retry);
    EXPECT_EQ(refusing.log, writing.log);
    EXPECT_EQ(refusing.count("immediate"), 1);
}

/// A first cut refused: the retry that cuts is the one traced.
// uses-cert: stamp GOLD 6DB1-E7D4-C0A7-F983
TEST(ShipModeEntry, ARefusedFirstCutTracesTheRetry)
{
    ShipRig rig;
    rig.charger.cutsRefused = 1;
    rig.battery.note(power::BatteryState::Critical);
    rig.run(Ms{0}, kLong + kLong);
    EXPECT_EQ(rig.count("disable"), 2);
    EXPECT_EQ(rig.count("trace"), power_test::kTracesPerShutdown);
    EXPECT_EQ(rig.trace.written.at(1).state, ShipState::Retrying);
    EXPECT_EQ(rig.trace.written.at(1).step, ShipStep::Retry);
}

}  // namespace
