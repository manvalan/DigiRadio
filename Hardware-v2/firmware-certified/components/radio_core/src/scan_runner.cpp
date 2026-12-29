// uses-cert: stamp-file GOLD 600E-BD38-3E76-B4E3
/// @file
/// The runner of the long operations.

#include "radio/scan_runner.hpp"

#include <utility>

#include "radio/chip_mute.hpp"

namespace radio {

namespace {

/// What an ended job publishes.
// uses-cert: stamp GOLD F2C2-F3E9-0333-E114
ScanOutcome outcomeOf(ScanStep step, const ScanTally& tally) noexcept
{
    return {.state = step == ScanStep::Failed ? ScanState::Failed
                                              : ScanState::Done,
            .completeness = step == ScanStep::Partial || tally.skipped > 0
                                ? ScanCompleteness::Incomplete
                                : ScanCompleteness::Complete,
            .tally = tally};
}

/// Whether the job ended on the station it looked for, and stays there.
// uses-cert: stamp GOLD BF72-CBE1-9ACC-4BA1
bool staysOnTheMatch(const ScanOutcome& outcome, ScanKind kind) noexcept
{
    return outcome.state == ScanState::Done &&
           outcome.tally.match.has_value() &&
           (kind == ScanKind::Seek || kind == ScanKind::Find);
}

}  // namespace

// uses-cert: stamp GOLD F0A8-840E-57E1-C915
ScanRunner::ScanRunner(const ScanContext& context,
                       IScanJobFactory& jobs) noexcept
    : context_(context),
      jobs_(jobs),
      desk_(context.radio, context.delay)
{
}

// uses-cert: stamp GOLD BE84-7410-82AB-3A4D
RadioStatus ScanRunner::start(const ScanRequest& request)
{
    if (job_ != nullptr) {
        return std::unexpected(RadioError::Busy);
    }
    job_ = jobs_.make(request);
    if (job_ == nullptr) {
        return std::unexpected(RadioError::BadArgument);
    }
    beginPreparing(request);
    return {};
}

// uses-cert: stamp GOLD 6E8C-0746-EA61-C9CC
RadioStatus ScanRunner::advance()
{
    if (job_ == nullptr) {
        return {};
    }
    const RadioStatus ready = prepare();
    if (!ready) {
        conclude(ScanStep::Failed);
        return ready;
    }
    const ScanStep step = job_->step();
    if (step != ScanStep::Continue) {
        conclude(step);
    }
    return {};
}

// uses-cert: stamp GOLD 98E7-CC44-6425-9FE6
void ScanRunner::cancel()
{
    if (job_ == nullptr) {
        return;
    }
    job_->abort();
    conclude(ScanStep::Failed);
}

// uses-cert: stamp GOLD B8BF-B73F-07FC-3278
void ScanRunner::discard()
{
    if (job_ == nullptr) {
        return;
    }
    job_->abort();
    muteChip(context_.radio, AudioMute::Unmuted);
    before_.reset();
    conclude(ScanStep::Failed);
}

// uses-cert: stamp GOLD 18E0-465C-200E-5C8E
void ScanRunner::drop()
{
    if (job_ != nullptr) {
        before_.reset();
        conclude(ScanStep::Failed);
    }
}

// uses-cert: stamp GOLD 185E-6699-8361-A560
ScanActivity ScanRunner::activity() const noexcept
{
    return job_ == nullptr ? ScanActivity::Idle : ScanActivity::Running;
}

// uses-cert: stamp GOLD 7121-59CF-8F02-A87C
void ScanRunner::beginPreparing(const ScanRequest& request)
{
    before_ = desk_.listening();
    kind_ = request.kind;
    // The band boots in the first turn: a boot of DAB takes seconds, and
    // the one who started the job is answered at once.
    preparing_ = request.band;
    context_.box.begin(request);
}

// uses-cert: stamp GOLD 44CB-5513-3B4E-FB4E
RadioStatus ScanRunner::prepare()
{
    if (!preparing_) {
        return {};
    }
    const Band band = *std::exchange(preparing_, std::nullopt);
    const RadioStatus ready = band == Band::Dab
                                  ? context_.radio.band.ensureDabPlan()
                                  : context_.radio.band.ensure(Band::Fm);
    if (ready && kind_ != ScanKind::Seek) {
        // After the boot: a new chip forgets the mute.
        muteChip(context_.radio, AudioMute::Muted);
    }
    return ready;
}

// uses-cert: stamp GOLD 88D5-9882-67BE-A497
void ScanRunner::conclude(ScanStep step)
{
    const ScanOutcome outcome = outcomeOf(step, job_->tally());
    job_ = nullptr;
    preparing_.reset();
    giveBack(outcome);
    // Published last: who waits for the end finds the radio back.
    context_.box.finish(outcome);
}

// uses-cert: stamp GOLD AEC1-11D2-99C1-5ECF
void ScanRunner::giveBack(const ScanOutcome& outcome)
{
    if (!before_) {
        return;
    }
    const bool stays = staysOnTheMatch(outcome, kind_);
    if (stays || desk_.restore(*before_) == RestoreOutcome::Restored) {
        // A station is tuned with no tune command: the one the job found,
        // or the one of before.
        context_.radio.selfTunes.add();
    }
    before_.reset();
    if (kind_ != ScanKind::Seek) {
        muteChip(context_.radio, AudioMute::Unmuted);
    }
}

}  // namespace radio
