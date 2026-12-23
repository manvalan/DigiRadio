// uses-cert: stamp-file GOLD 7A05-2715-0C7B-A1C8
/// @file
/// One connection to a speaker.

#include "bt1058/bt_connect_run.hpp"

#include "bt1058/bt_speaker_constants.hpp"
#include "bt1058/bt_speaker_lines.hpp"

namespace bt1058 {

namespace {

using Step = BtConnectStep;

/// The step the state of the module leads to.
// uses-cert: stamp GOLD 7508-ADF8-8E1F-8E2E
Step stepAfter(Step step, const BtA2dpProbe& probe,
               core::Instant<core::ms> now) noexcept
{
    if (step == Step::Idle && probe.isFree(now)) {
        return Step::Connect;
    }
    if (step == Step::Waiting && probe.isLinked()) {
        return Step::Audio;
    }
    return step;
}

}  // namespace

// uses-cert: stamp GOLD B2DB-1B7C-D196-3384
BtConnectRun::BtConnectRun(const BtConnectOrder& order)
    : line_(connectLine(order.mac)), budget_(order.budget)
{
}

// uses-cert: stamp GOLD E9E3-0D2B-F9E0-7691
std::optional<BtJobLine> BtConnectRun::nextLine(
    core::Instant<core::ms> now) const
{
    if (outcome_) {
        return std::nullopt;
    }
    if (step_ == Step::Release) {
        return BtJobLine{kAtDropA2dp};
    }
    if (step_ == Step::Connect) {
        return BtJobLine{line_,
                         core::Delay<core::ms>{kBtConnectAnswerMs}};
    }
    if (step_ == Step::Audio) {
        return BtJobLine{kAtStartAudio};
    }
    return isProbing() ? probe_.askLine(now) : std::nullopt;
}

// uses-cert: stamp GOLD 1199-6F8A-6393-9A2D
void BtConnectRun::markSent(core::Instant<core::ms> now)
{
    started_ = started_.value_or(now);
    switch (step_) {
        case Step::Release:
            probe_.enterStep(now);
            step_ = Step::AwaitRelease;
            break;
        case Step::Connect:
            // Only the state told from here on is of this connection.
            probe_.restart(now);
            step_ = Step::AwaitConnect;
            break;
        case Step::Audio:
            probe_.enterStep(now);
            step_ = Step::AwaitAudio;
            break;
        default:
            probe_.markAsked(now);
            break;
    }
}

// uses-cert: stamp GOLD 31C3-3465-AA6A-5AFA
void BtConnectRun::onEvent(const BtEvent& event) { probe_.onEvent(event); }

// uses-cert: stamp GOLD BC56-0FEC-1FC8-444A
void BtConnectRun::onAnswer(BtAnswerOutcome outcome)
{
    if (step_ == Step::AwaitRelease) {
        step_ = Step::Idle;
    } else if (step_ == Step::AwaitAudio) {
        step_ = Step::Streaming;
    } else if (step_ == Step::AwaitConnect) {
        step_ = Step::Waiting;
        if (outcome == BtAnswerOutcome::Error) {
            settleOnce(outcome_, std::unexpected(BtJobFailure::Refused));
        }
    }
}

// uses-cert: stamp GOLD C145-7D65-2EF5-1C57
void BtConnectRun::tick(core::Instant<core::ms> now)
{
    advance(now);
    expire(now);
}

// uses-cert: stamp GOLD FCFC-D328-1920-0D2F
void BtConnectRun::stop()
{
    settleOnce(outcome_, std::unexpected(BtJobFailure::Aborted));
}

// uses-cert: stamp GOLD 4B64-3326-A951-0323
std::optional<BtJobReport> BtConnectRun::report() const { return outcome_; }

// uses-cert: stamp GOLD 68B8-F2D5-68C1-CE79
bool BtConnectRun::isProbing() const noexcept
{
    return step_ == Step::Idle || step_ == Step::Waiting ||
           step_ == Step::Streaming;
}

// uses-cert: stamp GOLD 7734-072E-F0EF-2DCE
void BtConnectRun::expire(core::Instant<core::ms> now)
{
    if (!started_ || now - *started_ < budget_) {
        return;
    }
    if (probe_.isLinked()) {
        settleOnce(outcome_, BtScanList{});
    } else {
        settleOnce(outcome_, std::unexpected(BtJobFailure::TimedOut));
    }
}

// uses-cert: stamp GOLD 178D-C330-4EE7-AD2F
void BtConnectRun::advance(core::Instant<core::ms> now)
{
    step_ = stepAfter(step_, probe_, now);
    if (step_ == Step::Waiting && probe_.hasGivenUp()) {
        settleOnce(outcome_, std::unexpected(BtJobFailure::Refused));
    } else if (step_ == Step::Streaming && probe_.isSettled(now)) {
        settleOnce(outcome_, BtScanList{});
    }
}

}  // namespace bt1058
