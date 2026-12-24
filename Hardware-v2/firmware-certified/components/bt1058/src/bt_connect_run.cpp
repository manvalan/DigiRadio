// uses-cert: stamp-file GOLD 0E45-EE57-3910-E7A9
/// @file
/// One connection to a speaker.

#include "bt1058/bt_connect_run.hpp"

#include "bt1058/bt_speaker_constants.hpp"
#include "bt1058/bt_speaker_lines.hpp"

namespace bt1058 {

namespace {

using Step = BtConnectStep;

/// The step the state of the module leads to.
// uses-cert: stamp GOLD 3395-2076-07EA-299E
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

// uses-cert: stamp GOLD FBCB-4B63-8524-68B4
BtConnectRun::BtConnectRun(const BtConnectOrder& order)
    : line_(connectLine(order.mac)), budget_(order.budget)
{
}

// uses-cert: stamp GOLD B2E1-E0FB-07CA-14EC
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

// uses-cert: stamp GOLD 08B0-1396-29E7-AB93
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

// uses-cert: stamp GOLD 8872-D378-C25F-0C1D
void BtConnectRun::onEvent(const BtEvent& event) { probe_.onEvent(event); }

// uses-cert: stamp GOLD 7D80-F859-E1D1-597D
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

// uses-cert: stamp GOLD 88C7-CA41-8025-2876
void BtConnectRun::tick(core::Instant<core::ms> now)
{
    advance(now);
    expire(now);
}

// uses-cert: stamp GOLD 0CD5-B00A-B4C3-C2BD
void BtConnectRun::stop()
{
    settleOnce(outcome_, std::unexpected(BtJobFailure::Aborted));
}

// uses-cert: stamp GOLD BF05-9F22-3732-2DA4
std::optional<BtJobReport> BtConnectRun::report() const { return outcome_; }

// uses-cert: stamp GOLD 21F5-F355-BE1C-683A
bool BtConnectRun::isProbing() const noexcept
{
    return step_ == Step::Idle || step_ == Step::Waiting ||
           step_ == Step::Streaming;
}

// uses-cert: stamp GOLD 18D8-A30F-92E0-F360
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

// uses-cert: stamp GOLD E3CE-AE17-E255-7532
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
