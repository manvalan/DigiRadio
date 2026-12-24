// uses-cert: stamp-file GOLD 67E9-35DA-5B5E-6292
/// @file
/// Tests of the power-up sequence of the BT1058 on fake pins.
#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_pins.hpp"
#include "bt1058/bt_power_sequencer.hpp"
#include "bt_instants.hpp"
#include "bt_test_constants.hpp"

namespace {

using bt1058_test::at;
using bt1058::AnalogState;
using bt1058::BtPhase;
using bt1058::BtPin;
using bt1058::BtPinMode;
using bt1058::BtSignals;
using bt1058::ModuleSignal;

/// Every change the sequencer made to a pin, in order.
using PinLog = std::vector<std::pair<BtPin, BtPinMode>>;

/// Pins that only write down what they are asked.
// uses-cert: stamp GOLD CC64-F80D-F32C-4261
class RecordingPins final : public bt1058::IBtPins {
public:
    /// Writes into the log the test reads.
    // uses-cert: stamp GOLD 768F-C96E-8BC3-E68D
    explicit RecordingPins(PinLog& log) : log_(log) {}

    /// Records the change.
    // uses-cert: stamp GOLD 514B-B135-C884-ED88
    void set(BtPin pin, BtPinMode mode) override
    {
        log_.emplace_back(pin, mode);
    }

private:
    PinLog& log_;
};

/// Fixture: a sequencer over recording pins, ticked at times the test picks.
// uses-cert: stamp GOLD 3BC3-D944-EAAC-91CD
class PowerFixture : public ::testing::Test {
protected:
    PinLog log_;
    RecordingPins pins_{log_};
    bt1058::BtPowerSequencer sequencer_{pins_};

    /// Ticks with the analog supply on and the module silent or heard.
    // uses-cert: stamp GOLD 9C32-7245-AF17-2974
    void tickOn(std::int64_t nowMs,
                ModuleSignal module = ModuleSignal::Silent)
    {
        sequencer_.tick(at(nowMs), BtSignals{AnalogState::On, module});
    }

    /// Ticks with the analog supply off.
    // uses-cert: stamp GOLD 0911-C194-CA05-66F9
    void tickOff(std::int64_t nowMs)
    {
        sequencer_.tick(at(nowMs), BtSignals{AnalogState::Off,
                                         ModuleSignal::Silent});
    }

    /// Last mode a pin was put in; Float when it was never touched.
    // uses-cert: stamp GOLD D081-8C50-1371-4136
    BtPinMode lastModeOf(BtPin pin) const
    {
        BtPinMode mode = BtPinMode::Float;
        for (const auto& [changed, to] : log_) {
            if (changed == pin) {
                mode = to;
            }
        }
        return mode;
    }

    /// Powers up and lets the reset end, so that the pins are high.
    // uses-cert: stamp GOLD 1544-0076-1045-C197
    void reachWaiting()
    {
        tickOn(bt1058_test::kStartMs);
        tickOn(bt1058_test::kStartMs + bt1058::kBtResetLowMs);
    }
};

}  // namespace

/// With the analog supply off the sequencer drives nothing high or low.
// uses-cert: stamp GOLD DEA3-C119-38B7-C3D9
TEST_F(PowerFixture, AnalogOffNeverDrivesAPin)
{
    tickOff(bt1058_test::kStartMs);
    tickOff(bt1058_test::kStartMs + bt1058::kBtRetryPauseMs);

    EXPECT_EQ(sequencer_.phase(), BtPhase::Off);
    for (const auto& [pin, mode] : log_) {
        EXPECT_EQ(mode, BtPinMode::Float);
    }
}

/// The reset lasts the approved time: low just before, high at the time.
// uses-cert: stamp GOLD CCD0-D5BC-0878-1D34
TEST_F(PowerFixture, ResetStaysLowForTheApprovedTime)
{
    tickOn(bt1058_test::kStartMs);
    EXPECT_EQ(sequencer_.phase(), BtPhase::ResetLow);
    EXPECT_EQ(lastModeOf(BtPin::Reset), BtPinMode::Low);
    EXPECT_EQ(lastModeOf(BtPin::SysCtrl), BtPinMode::Low);

    tickOn(bt1058_test::kStartMs + bt1058::kBtResetLowMs - 1);
    EXPECT_EQ(sequencer_.phase(), BtPhase::ResetLow);
    tickOn(bt1058_test::kStartMs + bt1058::kBtResetLowMs);

    EXPECT_EQ(sequencer_.phase(), BtPhase::WaitingModule);
    EXPECT_EQ(lastModeOf(BtPin::Reset), BtPinMode::High);
    EXPECT_EQ(lastModeOf(BtPin::SysCtrl), BtPinMode::High);
}

/// The banner, or an OK, right after the pins went high makes it ready.
// uses-cert: stamp GOLD 00F4-423F-6461-23A9
TEST_F(PowerFixture, AnyAnswerMakesTheModuleReady)
{
    reachWaiting();

    tickOn(bt1058_test::kStartMs + bt1058::kBtResetLowMs + 1,
           ModuleSignal::Heard);

    EXPECT_EQ(sequencer_.phase(), BtPhase::Ready);
}

/// An answer at the very end of the time is still in time.
// uses-cert: stamp GOLD F659-6DCF-63E5-1C80
TEST_F(PowerFixture, AnAnswerAtTheLimitIsInTime)
{
    reachWaiting();
    const std::uint32_t high = bt1058_test::kStartMs + bt1058::kBtResetLowMs;

    tickOn(high + bt1058::kBtBannerTimeoutMs, ModuleSignal::Heard);

    EXPECT_EQ(sequencer_.phase(), BtPhase::Ready);
}

/// No answer for the whole time is NoAnswer, one millisecond later.
// uses-cert: stamp GOLD B96D-38AC-C5C4-50F4
TEST_F(PowerFixture, SilenceForTheWholeTimeIsNoAnswer)
{
    reachWaiting();
    const std::uint32_t high = bt1058_test::kStartMs + bt1058::kBtResetLowMs;

    tickOn(high + bt1058::kBtBannerTimeoutMs);
    EXPECT_EQ(sequencer_.phase(), BtPhase::WaitingModule);
    tickOn(high + bt1058::kBtBannerTimeoutMs + 1);

    EXPECT_EQ(sequencer_.phase(), BtPhase::NoAnswer);
}

/// After a failure the sequence waits the pause, then resets for the long
/// recovery time, and not the short one.
// uses-cert: stamp GOLD 37D3-5431-2026-E334
TEST_F(PowerFixture, RetryWaitsThenResetsForTheRecoveryTime)
{
    reachWaiting();
    const std::uint32_t failed = bt1058_test::kStartMs +
                                 bt1058::kBtResetLowMs +
                                 bt1058::kBtBannerTimeoutMs + 1;
    tickOn(failed);

    tickOn(failed + bt1058::kBtRetryPauseMs - 1);
    EXPECT_EQ(sequencer_.phase(), BtPhase::NoAnswer);
    tickOn(failed + bt1058::kBtRetryPauseMs);
    EXPECT_EQ(sequencer_.phase(), BtPhase::ResetLow);
    tickOn(failed + bt1058::kBtRetryPauseMs + bt1058::kBtResetLowMs);
    EXPECT_EQ(sequencer_.phase(), BtPhase::ResetLow);
    tickOn(failed + bt1058::kBtRetryPauseMs + bt1058::kBtRecoveryResetLowMs);

    EXPECT_EQ(sequencer_.phase(), BtPhase::WaitingModule);
}

/// The analog supply going off at any moment releases both pins at once, and
/// no pin is ever driven while it is off.
// uses-cert: stamp GOLD 7DD0-3BBB-C0CB-689B
TEST_F(PowerFixture, AnalogGoingOffReleasesThePins)
{
    reachWaiting();
    const std::size_t before = log_.size();

    tickOff(bt1058_test::kStartMs + bt1058::kBtResetLowMs + 1);

    EXPECT_EQ(sequencer_.phase(), BtPhase::Off);
    EXPECT_EQ(lastModeOf(BtPin::Reset), BtPinMode::Float);
    EXPECT_EQ(lastModeOf(BtPin::SysCtrl), BtPinMode::Float);
    for (std::size_t index = before; index < log_.size(); ++index) {
        EXPECT_EQ(log_[index].second, BtPinMode::Float);
    }
}

/// Supply back on after being off starts again with the short reset, even if
/// the last try had failed: the module was unpowered anyway.
// uses-cert: stamp GOLD BACF-6FC2-AAD5-ECD1
TEST_F(PowerFixture, PowerCycleStartsWithTheShortReset)
{
    reachWaiting();
    tickOn(bt1058_test::kStartMs + bt1058::kBtResetLowMs +
           bt1058::kBtBannerTimeoutMs + 1);
    ASSERT_EQ(sequencer_.phase(), BtPhase::NoAnswer);
    const std::uint32_t off = bt1058_test::kStartMs +
                              bt1058::kBtBannerTimeoutMs * 2;
    tickOff(off);

    const std::uint32_t again = off + bt1058::kBtBannerTimeoutMs;
    tickOn(again);
    tickOn(again + bt1058::kBtResetLowMs);

    EXPECT_EQ(sequencer_.phase(), BtPhase::WaitingModule);
}

/// The waits are right across the wrap of the 32-bit time.
// uses-cert: stamp GOLD 26EC-732C-172B-5402
TEST_F(PowerFixture, TheWaitsSurviveTheWrapOfTheTime)
{
    const std::int64_t start =
        std::numeric_limits<std::uint32_t>::max() - bt1058_test::kWrapMarginMs;

    tickOn(start);
    tickOn(start + bt1058::kBtResetLowMs);

    EXPECT_EQ(sequencer_.phase(), BtPhase::WaitingModule);
    EXPECT_EQ(sequencer_.sinceHighMs(at(start + bt1058::kBtResetLowMs + 1)),
              core::Delay<core::ms>{1});
}

/// A ready module stays ready when it goes quiet, and the pins are not
/// written again.
// uses-cert: stamp GOLD C2BD-1C3D-02E0-058E
TEST_F(PowerFixture, ReadyStaysReadyAndWritesNoMorePins)
{
    reachWaiting();
    tickOn(bt1058_test::kStartMs + bt1058::kBtResetLowMs + 1,
           ModuleSignal::Heard);
    const std::size_t writes = log_.size();

    tickOn(bt1058_test::kStartMs + bt1058::kBtBannerTimeoutMs * 2);

    EXPECT_EQ(sequencer_.phase(), BtPhase::Ready);
    EXPECT_EQ(log_.size(), writes);
}

/// The time since the pins went high is zero before and after the wait.
// uses-cert: stamp GOLD CAB7-8967-3058-160B
TEST_F(PowerFixture, SinceHighIsZeroOutsideTheWait)
{
    EXPECT_EQ(sequencer_.sinceHighMs(at(bt1058_test::kStartMs)),
              core::Delay<core::ms>{0});
    tickOn(bt1058_test::kStartMs);
    EXPECT_EQ(sequencer_.sinceHighMs(at(bt1058_test::kStartMs)),
              core::Delay<core::ms>{0});
}

/// The first step with the analog supply off releases both pins once, so
/// that their state never depends on what the GPIOs held after the reset of
/// the processor; later steps write nothing more.
// uses-cert: stamp GOLD E3BF-0309-CFE1-2647
TEST_F(PowerFixture, FirstStepWithAnalogOffReleasesBothPinsOnce)
{
    tickOff(bt1058_test::kStartMs);
    const PinLog first = log_;
    tickOff(bt1058_test::kStartMs + 1);

    EXPECT_EQ(first, (PinLog{{BtPin::Reset, BtPinMode::Float},
                             {BtPin::SysCtrl, BtPinMode::Float}}));
    EXPECT_EQ(log_, first);
}

/// A ready module that stopped answering goes back to NoAnswer, then after
/// the pause it is reset for the long recovery time.
// uses-cert: stamp GOLD 7678-C051-4C38-03E5
TEST_F(PowerFixture, ALostModuleIsResetAgainAfterThePause)
{
    reachWaiting();
    const std::uint32_t high = bt1058_test::kStartMs + bt1058::kBtResetLowMs;
    tickOn(high + 1, ModuleSignal::Heard);

    tickOn(high + bt1058::kBtBannerTimeoutMs, ModuleSignal::Lost);
    EXPECT_EQ(sequencer_.phase(), BtPhase::NoAnswer);
    const std::uint32_t retry =
        high + bt1058::kBtBannerTimeoutMs + bt1058::kBtRetryPauseMs;
    tickOn(retry);
    tickOn(retry + bt1058::kBtResetLowMs);

    EXPECT_EQ(sequencer_.phase(), BtPhase::ResetLow);
}

/// A mute module is tried again after growing pauses, up to a ceiling.
// uses-cert: stamp GOLD E78B-510D-3D23-3C6C
TEST_F(PowerFixture, TheWaitsOfAMuteModuleGrowUpToACeiling)
{
    reachWaiting();
    std::int64_t failed = bt1058_test::kStartMs + bt1058::kBtResetLowMs +
                          bt1058::kBtBannerTimeoutMs + 1;
    tickOn(failed);
    auto pauses = std::vector<std::uint32_t>(
        bt1058::kBtRetryPausesMs.begin(), bt1058::kBtRetryPausesMs.end());
    pauses.push_back(pauses.back());
    for (const std::uint32_t pause : pauses) {
        tickOn(failed + pause - 1);
        ASSERT_EQ(sequencer_.phase(), BtPhase::NoAnswer) << pause;
        tickOn(failed + pause);
        ASSERT_EQ(sequencer_.phase(), BtPhase::ResetLow) << pause;
        const auto high = failed + pause + bt1058::kBtRecoveryResetLowMs;
        tickOn(high);
        failed = high + bt1058::kBtBannerTimeoutMs + 1;
        tickOn(failed);
    }
}

/// A module heard again starts from the first pause.
// uses-cert: stamp GOLD 213C-2173-7523-229C
TEST_F(PowerFixture, AModuleHeardAgainStartsTheWaitsOver)
{
    reachWaiting();
    std::int64_t now = bt1058_test::kStartMs + bt1058::kBtResetLowMs +
                       bt1058::kBtBannerTimeoutMs + 1;
    tickOn(now);
    now += bt1058::kBtRetryPauseMs;
    tickOn(now);
    now += bt1058::kBtRecoveryResetLowMs;
    tickOn(now);
    tickOn(now, ModuleSignal::Heard);
    tickOn(now, ModuleSignal::Lost);
    tickOn(now + bt1058::kBtRetryPauseMs);
    EXPECT_EQ(sequencer_.phase(), BtPhase::ResetLow);
}

