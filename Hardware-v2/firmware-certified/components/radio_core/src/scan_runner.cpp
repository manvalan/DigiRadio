// uses-cert: stamp-file GOLD 5841-6A29-6EB8-CD16
/// @file
/// The runner of the long operations.

#include "radio/scan_runner.hpp"

#include "radio/audio_properties.hpp"
#include "radio/si_command.hpp"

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

// uses-cert: stamp GOLD 82AF-133E-C464-EF3C
ScanRunner::ScanRunner(const ScanContext& context,
                       IScanJobFactory& jobs) noexcept
    : context_(context),
      jobs_(jobs),
      desk_(context.radio, context.delay)
{
}

// uses-cert: stamp GOLD 52ED-6F62-2699-83A9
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
            setMute(AudioMute::Muted);
        }
        context_.box.begin(request);
        return {};
    });
}

// uses-cert: stamp GOLD 0CF1-7FF0-4BC1-AC94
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

// uses-cert: stamp GOLD 6BB6-3EA8-C668-2251
void ScanRunner::cancel()
{
    if (job_ == nullptr) {
        return;
    }
    job_->abort();
    conclude(ScanStep::Failed);
}

// uses-cert: stamp GOLD E092-259C-0D8A-9792
void ScanRunner::discard()
{
    if (job_ == nullptr) {
        return;
    }
    job_->abort();
    setMute(AudioMute::Unmuted);
    before_.reset();
    conclude(ScanStep::Failed);
}

// uses-cert: stamp GOLD 2527-EDE8-19BC-600F
void ScanRunner::drop()
{
    if (job_ != nullptr) {
        before_.reset();
        conclude(ScanStep::Failed);
    }
}

// uses-cert: stamp GOLD 621C-666B-6953-E040
ScanActivity ScanRunner::activity() const noexcept
{
    return job_ == nullptr ? ScanActivity::Idle : ScanActivity::Running;
}

// uses-cert: stamp GOLD FFB0-177B-DE16-6D5D
RadioStatus ScanRunner::prepare(const ScanRequest& request)
{
    if (request.band == Band::Dab) {
        return context_.radio.band.ensureDabPlan();
    }
    return context_.radio.band.ensure(Band::Fm);
}

// uses-cert: stamp GOLD 3CD2-4A70-497D-1F80
void ScanRunner::conclude(ScanStep step)
{
    const ScanOutcome outcome = outcomeOf(step, job_->tally());
    job_ = nullptr;
    giveBack(outcome);
    // Published last: who waits for the end finds the radio back.
    context_.box.finish(outcome);
}

// uses-cert: stamp GOLD 0AE8-A59C-04DF-EE7A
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
        setMute(AudioMute::Unmuted);
    }
}

// uses-cert: stamp GOLD A22A-13E5-0834-AC18
void ScanRunner::setMute(AudioMute mute)
{
    const RadioBoot chip = context_.radio.band.chip();
    if (chip.run != ChipRun::Booted) {
        return;
    }
    TunerLink& link = chip.band == Band::Dab ? context_.radio.dabLink
                                             : context_.radio.fmLink;
    // A chip that refuses it keeps its sound: the scan goes on.
    static_cast<void>(
        link.send(setProperty(DigitalAudioProperties::mute(mute))));
}

}  // namespace radio
