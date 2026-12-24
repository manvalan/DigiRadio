// uses-cert: stamp-file GOLD DD35-DC05-A8B7-F5FA
/// @file
/// The one order the session is carrying out.

#include "bt1058/bt_speaker_job.hpp"

#include <variant>

#include "bt1058/bt_connect_run.hpp"
#include "bt1058/bt_disconnect_run.hpp"
#include "bt1058/bt_forget_run.hpp"
#include "bt1058/bt_scan_run.hpp"
#include "bt1058/bt_speaker_constants.hpp"

namespace bt1058 {

namespace {

/// The order that carries out each kind of request.
// uses-cert: stamp GOLD 3539-8C4A-D726-D4E2
struct RunMaker {
    // uses-cert: stamp GOLD 8650-AE14-4BCF-7845
    std::unique_ptr<IBtJobRun> operator()(const BtScanOrder& order) const
    {
        return std::make_unique<BtScanRun>(order);
    }

    // uses-cert: stamp GOLD 3B08-EA9E-D0C8-AF63
    std::unique_ptr<IBtJobRun> operator()(const BtConnectOrder& order) const
    {
        return std::make_unique<BtConnectRun>(order);
    }

    // uses-cert: stamp GOLD AF7E-B147-61D8-8E52
    std::unique_ptr<IBtJobRun> operator()(const BtDisconnectOrder&) const
    {
        return std::make_unique<BtDisconnectRun>();
    }

    // uses-cert: stamp GOLD 6E32-45B3-D172-652C
    std::unique_ptr<IBtJobRun> operator()(const BtForgetOrder& order) const
    {
        return std::make_unique<BtForgetRun>(order);
    }
};

// uses-cert: stamp GOLD D0E8-A9B1-869F-18ED
std::unique_ptr<IBtJobRun> makeRun(const BtOrder& order)
{
    return std::visit(RunMaker{}, order);
}

/// Moves the end of an order that has one, and drops the order.
// uses-cert: stamp GOLD D71C-5141-4405-2742
void takeEnd(std::unique_ptr<IBtJobRun>& run,
             std::optional<BtJobReport>& report, std::size_t& discarded)
{
    if (const auto end = run->report()) {
        report = end;
        discarded += run->discarded();
        run.reset();
    }
}

}  // namespace

// uses-cert: stamp GOLD 78E9-75B2-9B9E-E28D
void BtSpeakerJob::start(const BtOrder& order)
{
    run_ = makeRun(order);
    report_.reset();
    silences_ = 0;
}

// uses-cert: stamp GOLD A09B-1C6A-D29D-76FC
std::optional<BtOutgoing> BtSpeakerJob::nextLine(
    core::Instant<core::ms> now) const
{
    const auto line = run_ ? run_->nextLine(now) : audio_.nextLine(now);
    if (!line) {
        return std::nullopt;
    }
    const auto owner = run_ ? BtCommandOwner::Job : BtCommandOwner::Audio;
    return BtOutgoing{line->text, owner, line->budget};
}

// uses-cert: stamp GOLD 9086-5B4E-13A3-23DD
void BtSpeakerJob::markSent(BtCommandOwner owner,
                            core::Instant<core::ms> now)
{
    if (owner == BtCommandOwner::Audio) {
        audio_.markSent(now);
    } else if (run_) {
        run_->markSent(now);
    }
}

// uses-cert: stamp GOLD 0643-9DA3-0380-F4A2
void BtSpeakerJob::onEvent(const BtEvent& event)
{
    if (!run_) {
        return;
    }
    if (event.kind == BtEventKind::Banner) {
        abort(BtJobFailure::Aborted);
        return;
    }
    run_->onEvent(event);
    takeEnd(run_, report_, discarded_);
}

// uses-cert: stamp GOLD 7AC2-C8AB-32AC-9ACC
void BtSpeakerJob::onAnswer(BtAnswerOutcome outcome)
{
    if (!run_) {
        return;
    }
    silences_ = outcome == BtAnswerOutcome::TimedOut ? silences_ + 1 : 0;
    run_->onAnswer(outcome);
    takeEnd(run_, report_, discarded_);
    if (silences_ >= kBtJobSilences) {
        abort(BtJobFailure::NoAnswer);
    }
}

// uses-cert: stamp GOLD D35A-9EB1-CDF4-38D6
void BtSpeakerJob::tick(core::Instant<core::ms> now, A2dpState a2dp)
{
    audio_.tick(now, a2dp);
    if (run_) {
        run_->tick(now);
        takeEnd(run_, report_, discarded_);
    }
}

// uses-cert: stamp GOLD 0C4D-18DA-36FE-5CFE
void BtSpeakerJob::abort(BtJobFailure failure) noexcept
{
    if (run_) {
        discarded_ += run_->discarded();
        report_ = std::unexpected(failure);
        run_.reset();
    }
}

// uses-cert: stamp GOLD FA1A-D5AD-AE23-86F2
void BtSpeakerJob::cancel()
{
    if (run_) {
        run_->stop();
        takeEnd(run_, report_, discarded_);
    }
}

// uses-cert: stamp GOLD D410-B3A3-7616-550D
bool BtSpeakerJob::isExclusive() const noexcept { return run_ != nullptr; }

// uses-cert: stamp GOLD 0CED-5FBC-BE63-5F13
const std::optional<BtJobReport>& BtSpeakerJob::report() const noexcept
{
    return report_;
}

// uses-cert: stamp GOLD 811D-9F96-4A26-C81B
void BtSpeakerJob::consumeReport() noexcept { report_.reset(); }

// uses-cert: stamp GOLD 4184-13B7-C858-9EF1
std::size_t BtSpeakerJob::discardedLines() const noexcept
{
    return discarded_;
}

}  // namespace bt1058
