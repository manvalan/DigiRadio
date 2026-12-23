// uses-cert: stamp-file GOLD 1BA9-C98B-27CC-9310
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
// uses-cert: stamp GOLD 7CCE-E86B-26BF-D727
struct RunMaker {
    // uses-cert: stamp GOLD 8BE3-8D51-D7EA-5819
    std::unique_ptr<IBtJobRun> operator()(const BtScanOrder& order) const
    {
        return std::make_unique<BtScanRun>(order);
    }

    // uses-cert: stamp GOLD 879A-60F9-CD3A-07A3
    std::unique_ptr<IBtJobRun> operator()(const BtConnectOrder& order) const
    {
        return std::make_unique<BtConnectRun>(order);
    }

    // uses-cert: stamp GOLD 9B42-38DE-1038-4A2A
    std::unique_ptr<IBtJobRun> operator()(const BtDisconnectOrder&) const
    {
        return std::make_unique<BtDisconnectRun>();
    }

    // uses-cert: stamp GOLD BDBD-6646-543E-341D
    std::unique_ptr<IBtJobRun> operator()(const BtForgetOrder& order) const
    {
        return std::make_unique<BtForgetRun>(order);
    }
};

// uses-cert: stamp GOLD 71DD-36C7-E8CB-9743
std::unique_ptr<IBtJobRun> makeRun(const BtOrder& order)
{
    return std::visit(RunMaker{}, order);
}

/// Moves the end of an order that has one, and drops the order.
// uses-cert: stamp GOLD F3E3-418C-4594-ED2A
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

// uses-cert: stamp GOLD 809F-1493-1EAA-3BA5
void BtSpeakerJob::start(const BtOrder& order)
{
    run_ = makeRun(order);
    report_.reset();
    silences_ = 0;
}

// uses-cert: stamp GOLD 354A-7016-CCC4-BDAE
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

// uses-cert: stamp GOLD DB3D-EF20-75BD-11B7
void BtSpeakerJob::markSent(BtCommandOwner owner,
                            core::Instant<core::ms> now)
{
    if (owner == BtCommandOwner::Audio) {
        audio_.markSent(now);
    } else if (run_) {
        run_->markSent(now);
    }
}

// uses-cert: stamp GOLD 464C-0CD5-A9C5-8035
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

// uses-cert: stamp GOLD 11D5-DBD7-AF0F-7022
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

// uses-cert: stamp GOLD 887B-9162-B937-E5E1
void BtSpeakerJob::tick(core::Instant<core::ms> now, A2dpState a2dp)
{
    audio_.tick(now, a2dp);
    if (run_) {
        run_->tick(now);
        takeEnd(run_, report_, discarded_);
    }
}

// uses-cert: stamp GOLD 8E41-6FB1-7ABD-4C94
void BtSpeakerJob::abort(BtJobFailure failure) noexcept
{
    if (run_) {
        discarded_ += run_->discarded();
        report_ = std::unexpected(failure);
        run_.reset();
    }
}

// uses-cert: stamp GOLD C1CB-6C9E-7227-9603
void BtSpeakerJob::cancel()
{
    if (run_) {
        run_->stop();
        takeEnd(run_, report_, discarded_);
    }
}

// uses-cert: stamp GOLD 1B13-122B-FDC3-CEE8
bool BtSpeakerJob::isExclusive() const noexcept { return run_ != nullptr; }

// uses-cert: stamp GOLD 0D49-1BCA-A23D-225D
const std::optional<BtJobReport>& BtSpeakerJob::report() const noexcept
{
    return report_;
}

// uses-cert: stamp GOLD 3568-7748-E950-3BA7
void BtSpeakerJob::consumeReport() noexcept { report_.reset(); }

// uses-cert: stamp GOLD 7E59-8B78-1E16-C534
std::size_t BtSpeakerJob::discardedLines() const noexcept
{
    return discarded_;
}

}  // namespace bt1058
