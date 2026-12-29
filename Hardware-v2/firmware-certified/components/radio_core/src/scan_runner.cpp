// uses-cert: stamp-file GOLD C3CA-17B9-98B9-BA82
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

// uses-cert: stamp GOLD 681F-D984-03C9-5B3A
ScanRunner::ScanRunner(const ScanContext& context,
                       IScanJobFactory& jobs) noexcept
    : context_(context),
      jobs_(jobs),
      desk_(context.radio, context.delay)
{
}

// uses-cert: stamp GOLD E4C3-738B-FE35-F3DD
RadioStatus ScanRunner::start(const ScanRequest& request)
{
    if (job_ != nullptr) {
        return std::unexpected(RadioError::Busy);
    }
    before_ = desk_.listening();
    kind_ = request.kind;
    preparing_ = request.band;
    return prepare().and_then([&]() -> RadioStatus {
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

// uses-cert: stamp GOLD 0475-BCB5-2644-18D2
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

// uses-cert: stamp GOLD 20EC-DD14-CDCA-4BF9
void ScanRunner::cancel()
{
    if (job_ == nullptr) {
        return;
    }
    job_->abort();
    conclude(ScanStep::Failed);
}

// uses-cert: stamp GOLD EB72-6704-5F43-D84D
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

// uses-cert: stamp GOLD 049A-A97D-843E-456A
void ScanRunner::drop()
{
    if (job_ != nullptr) {
        before_.reset();
        conclude(ScanStep::Failed);
    }
}

// uses-cert: stamp GOLD 66FB-67D8-BA0E-076D
ScanActivity ScanRunner::activity() const noexcept
{
    return job_ == nullptr ? ScanActivity::Idle : ScanActivity::Running;
}

// uses-cert: stamp GOLD 55F6-912F-D50D-4C7E
RadioStatus ScanRunner::prepare()
{
    if (!preparing_) {
        return {};
    }
    const Band band = *std::exchange(preparing_, std::nullopt);
    if (band == Band::Dab) {
        return context_.radio.band.ensureDabPlan();
    }
    return context_.radio.band.ensure(Band::Fm);
}

// uses-cert: stamp GOLD 72DC-AE2C-717B-7486
void ScanRunner::conclude(ScanStep step)
{
    const ScanOutcome outcome = outcomeOf(step, job_->tally());
    job_ = nullptr;
    giveBack(outcome);
    // Published last: who waits for the end finds the radio back.
    context_.box.finish(outcome);
}

// uses-cert: stamp GOLD A422-5349-DB0F-09D4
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
