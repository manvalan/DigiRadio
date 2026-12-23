// uses-cert: stamp-file GOLD 97D3-A1D0-8B24-DA7D
/// @file
/// The removal of the pairing of a speaker.

#include "bt1058/bt_forget_run.hpp"

#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_speaker_constants.hpp"
#include "bt1058/bt_speaker_lines.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD A3A6-7516-8CF0-0373
BtForgetRun::BtForgetRun(const BtForgetOrder& order)
    : line_(kAtUnpairPrefix + btMacText(order.mac) + kBtLineEnd),
      list_(order.mac)
{
}

// uses-cert: stamp GOLD 03F0-3000-3F72-AE63
std::optional<BtJobLine> BtForgetRun::nextLine(
    core::Instant<core::ms> now) const
{
    if (outcome_) {
        return std::nullopt;
    }
    switch (step_) {
        case Step::Drop:
            return BtJobLine{kAtDropAll};
        case Step::Settle:
            return probe_.askLine(now);
        case Step::Remove:
            return BtJobLine{line_};
        case Step::List:
            return BtJobLine{kAtPairedList};
        default:
            return std::nullopt;
    }
}

// uses-cert: stamp GOLD ADA1-75E6-0503-9437
void BtForgetRun::markSent(core::Instant<core::ms> now)
{
    switch (step_) {
        case Step::Drop:
            probe_.enterStep(now);
            step_ = Step::AwaitDrop;
            break;
        case Step::Remove:
            step_ = Step::AwaitRemove;
            break;
        case Step::List:
            list_.restart();
            step_ = Step::AwaitList;
            break;
        default:
            probe_.markAsked(now);
            break;
    }
}

// uses-cert: stamp GOLD AAF6-07FD-A628-16EB
void BtForgetRun::onEvent(const BtEvent& event)
{
    probe_.onEvent(event);
    if (step_ == Step::AwaitList) {
        list_.onEvent(event);
    }
}

// uses-cert: stamp GOLD B9E1-B59A-1446-0764
void BtForgetRun::onAnswer(BtAnswerOutcome outcome)
{
    if (step_ == Step::AwaitDrop) {
        step_ = Step::Settle;
    } else if (step_ == Step::AwaitRemove) {
        step_ = Step::List;
    } else if (step_ == Step::AwaitList) {
        readBack(outcome);
    }
}

// uses-cert: stamp GOLD 1E28-5127-B9FD-5EEB
void BtForgetRun::tick(core::Instant<core::ms> now)
{
    if (step_ == Step::Settle && probe_.isFree(now)) {
        step_ = Step::Remove;
    }
}

// uses-cert: stamp GOLD 0567-040F-43C7-A6EA
void BtForgetRun::stop()
{
    settleOnce(outcome_, std::unexpected(BtJobFailure::Aborted));
}

// uses-cert: stamp GOLD 8F40-2869-BAF4-0CA1
std::optional<BtJobReport> BtForgetRun::report() const { return outcome_; }

// uses-cert: stamp GOLD 6E2D-C65F-9125-6855
void BtForgetRun::readBack(BtAnswerOutcome outcome)
{
    if (outcome != BtAnswerOutcome::Ok) {
        const auto failure = outcome == BtAnswerOutcome::TimedOut
                                 ? BtJobFailure::NoAnswer
                                 : BtJobFailure::Refused;
        settleOnce(outcome_, std::unexpected(failure));
    } else if (list_.confirmsGone()) {
        settleOnce(outcome_, BtScanList{});
    } else if (list_.stillHolds() && list_.index() && !byIndex_) {
        line_ = kAtUnpairPrefix + std::to_string(*list_.index()) +
                kBtLineEnd;
        byIndex_ = true;
        step_ = Step::Remove;
    } else {
        settleOnce(outcome_, std::unexpected(BtJobFailure::Refused));
    }
}

}  // namespace bt1058
