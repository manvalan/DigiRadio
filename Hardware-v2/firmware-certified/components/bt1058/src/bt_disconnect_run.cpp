// uses-cert: stamp-file GOLD 7DE9-8537-B1B6-DF4B
/// @file
/// The end of the connection.

#include "bt1058/bt_disconnect_run.hpp"

#include "bt1058/bt_speaker_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 34DB-5114-8B46-DB07
std::optional<BtJobLine> BtDisconnectRun::nextLine(
    core::Instant<core::ms>) const
{
    if (outcome_ || step_ != Step::Send) {
        return std::nullopt;
    }
    return BtJobLine{kAtDropA2dp};
}

// uses-cert: stamp GOLD BB0B-F551-4701-5E99
void BtDisconnectRun::markSent(core::Instant<core::ms>)
{
    step_ = Step::Await;
}

// uses-cert: stamp GOLD F159-1190-83B5-501F
void BtDisconnectRun::onEvent(const BtEvent&) {}

// uses-cert: stamp GOLD 2306-1EA1-E959-4F4D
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

// uses-cert: stamp GOLD EED1-38B0-4F8D-D4A9
void BtDisconnectRun::tick(core::Instant<core::ms>) {}

// uses-cert: stamp GOLD 4F0A-9F78-FDE9-79CB
void BtDisconnectRun::stop()
{
    if (!outcome_) {
        outcome_ = std::unexpected(BtJobFailure::Aborted);
    }
}

// uses-cert: stamp GOLD 17B7-380C-2FE1-47A8
std::optional<BtJobReport> BtDisconnectRun::report() const
{
    return outcome_;
}

}  // namespace bt1058
