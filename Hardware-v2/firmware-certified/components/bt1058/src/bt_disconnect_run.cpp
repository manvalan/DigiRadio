// uses-cert: stamp-file GOLD 050C-B830-EBA2-8735
/// @file
/// The end of the connection.

#include "bt1058/bt_disconnect_run.hpp"

#include "bt1058/bt_speaker_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 8B80-C27D-86C8-DB5B
std::optional<BtJobLine> BtDisconnectRun::nextLine(
    core::Instant<core::ms>) const
{
    if (outcome_ || step_ != Step::Send) {
        return std::nullopt;
    }
    return BtJobLine{kAtDropA2dp};
}

// uses-cert: stamp GOLD 39CA-3398-C5CC-5BC8
void BtDisconnectRun::markSent(core::Instant<core::ms>)
{
    step_ = Step::Await;
}

// uses-cert: stamp GOLD 4BEA-59DF-4797-1943
void BtDisconnectRun::onEvent(const BtEvent&) {}

// uses-cert: stamp GOLD E029-A311-3224-CA23
void BtDisconnectRun::onAnswer(BtAnswerOutcome outcome)
{
    if (step_ != Step::Await || outcome_) {
        return;
    }
    if (outcome == BtAnswerOutcome::TimedOut) {
        outcome_ = std::unexpected(BtJobFailure::NoAnswer);
    } else {
        outcome_ = BtScanList{};
    }
}

// uses-cert: stamp GOLD DB46-DCB2-0632-331E
void BtDisconnectRun::tick(core::Instant<core::ms>) {}

// uses-cert: stamp GOLD E6D9-C9DF-2F93-42BD
void BtDisconnectRun::stop()
{
    settleOnce(outcome_, std::unexpected(BtJobFailure::Aborted));
}

// uses-cert: stamp GOLD 249C-FD15-A35A-2001
std::optional<BtJobReport> BtDisconnectRun::report() const
{
    return outcome_;
}

}  // namespace bt1058
