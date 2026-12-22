// uses-cert: stamp-file GOLD C934-C5A9-2B5B-7378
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

// uses-cert: stamp GOLD 1E21-3C31-088D-07B3
BtConnectRun::BtConnectRun(const BtConnectOrder& order)
    : line_(connectLine(order.mac)), budget_(order.budget)
{
}

// uses-cert: stamp GOLD F80C-E0E8-8743-EF15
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

// uses-cert: stamp GOLD 4493-3BB0-7956-2991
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

// uses-cert: stamp GOLD 248E-82BE-536B-3FC5
void BtConnectRun::onEvent(const BtEvent& event) { probe_.onEvent(event); }

// uses-cert: stamp GOLD 6437-4952-90A7-2569
void BtConnectRun::onAnswer(BtAnswerOutcome outcome)
{
    if (step_ == Step::AwaitRelease) {
        step_ = Step::Idle;
    } else if (step_ == Step::AwaitAudio) {
        step_ = Step::Streaming;
    } else if (step_ == Step::AwaitConnect) {
        step_ = Step::Waiting;
        if (outcome == BtAnswerOutcome::Error) {
            finish(std::unexpected(BtJobFailure::Refused));
        }
    }
}

// uses-cert: stamp GOLD 8104-8622-068D-1604
void BtConnectRun::tick(core::Instant<core::ms> now)
{
    advance(now);
    expire(now);
}

// uses-cert: stamp GOLD A0C7-67A8-3056-FE79
void BtConnectRun::stop()
{
    finish(std::unexpected(BtJobFailure::Aborted));
}

// uses-cert: stamp GOLD 0A23-144F-65DA-438A
std::optional<BtJobReport> BtConnectRun::report() const { return outcome_; }

// uses-cert: stamp GOLD 1F6F-3D59-D729-15DA
bool BtConnectRun::isProbing() const noexcept
{
    return step_ == Step::Idle || step_ == Step::Waiting ||
           step_ == Step::Streaming;
}

// uses-cert: stamp GOLD A8B3-ED08-FD1B-5DCF
void BtConnectRun::expire(core::Instant<core::ms> now)
{
    if (!started_ || now - *started_ < budget_) {
        return;
    }
    if (probe_.isLinked()) {
        finish(BtScanList{});
    } else {
        finish(std::unexpected(BtJobFailure::TimedOut));
    }
}

// uses-cert: stamp GOLD ECE7-8246-98C1-555C
void BtConnectRun::advance(core::Instant<core::ms> now)
{
    step_ = stepAfter(step_, probe_, now);
    if (step_ == Step::Waiting && probe_.hasGivenUp()) {
        finish(std::unexpected(BtJobFailure::Refused));
    } else if (step_ == Step::Streaming && probe_.isSettled(now)) {
        finish(BtScanList{});
    }
}

// uses-cert: stamp GOLD A8B2-5633-7E14-3598
void BtConnectRun::finish(const BtJobReport& outcome)
{
    if (!outcome_) {
        outcome_ = outcome;
    }
}

}  // namespace bt1058
