// uses-cert: stamp-file GOLD DEFA-E6B8-3EE7-A79D
/// @file
/// The runner of the long operations.

#include "radio/scan_runner.hpp"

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

// uses-cert: stamp GOLD 2826-4207-0D9C-7070
ScanRunner::ScanRunner(const ScanContext& context,
                       IScanJobFactory& jobs) noexcept
    : context_(context),
      jobs_(jobs),
      desk_(context.radio, context.delay)
{
}

// uses-cert: stamp GOLD B17D-066F-5260-B18E
RadioStatus ScanRunner::start(const ScanRequest& request)
{
    if (job_ != nullptr) {
        return std::unexpected(RadioError::Busy);
    }
    before_ = desk_.listening();
    kind_ = request.kind;
    return prepare(request).and_then([&]() -> RadioStatus {
        job_ = jobs_.make(request);
        if (job_ == nullptr) {
            static_cast<void>(desk_.restore(*before_));
            return std::unexpected(RadioError::BadArgument);
        }
        if (kind_ != ScanKind::Seek) {
            muteChip(context_.radio, AudioMute::Muted);
        }
        context_.box.begin(request);
        return {};
    });
}

// uses-cert: stamp GOLD 32DB-286E-A7A1-D244
RadioStatus ScanRunner::advance()
{
    if (job_ == nullptr) {
        return {};
    }
    const ScanStep step = job_->step();
    if (step != ScanStep::Continue) {
        conclude(step);
    }
    return {};
}

// uses-cert: stamp GOLD 1B15-4565-4073-98BB
void ScanRunner::cancel()
{
    if (job_ == nullptr) {
        return;
    }
    job_->abort();
    conclude(ScanStep::Failed);
}

// uses-cert: stamp GOLD 78CD-9BA7-B2A1-6F51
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

// uses-cert: stamp GOLD 1334-F1D4-565B-5440
void ScanRunner::drop()
{
    if (job_ != nullptr) {
        before_.reset();
        conclude(ScanStep::Failed);
    }
}

// uses-cert: stamp GOLD 2615-3847-F72E-84D7
ScanActivity ScanRunner::activity() const noexcept
{
    return job_ == nullptr ? ScanActivity::Idle : ScanActivity::Running;
}

// uses-cert: stamp GOLD EB56-18E4-AFBB-0E83
RadioStatus ScanRunner::prepare(const ScanRequest& request)
{
    if (request.band == Band::Dab) {
        return context_.radio.band.ensureDabPlan();
    }
    return context_.radio.band.ensure(Band::Fm);
}

// uses-cert: stamp GOLD 1373-E221-8B96-EEB3
void ScanRunner::conclude(ScanStep step)
{
    const ScanOutcome outcome = outcomeOf(step, job_->tally());
    job_ = nullptr;
    giveBack(outcome);
    // Published last: who waits for the end finds the radio back.
    context_.box.finish(outcome);
}

// uses-cert: stamp GOLD FBC6-1C07-5D4E-0E93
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
