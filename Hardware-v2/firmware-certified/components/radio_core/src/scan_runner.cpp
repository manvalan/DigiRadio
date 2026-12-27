// uses-cert: stamp-file GOLD B34A-C245-AE90-7218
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

}  // namespace

// uses-cert: stamp GOLD 210A-521C-7A74-C6F9
ScanRunner::ScanRunner(const ScanContext& context,
                       IScanJobFactory& jobs) noexcept
    : context_(context),
      jobs_(jobs),
      desk_(context.radio, context.delay)
{
}

// uses-cert: stamp GOLD 1E70-D68B-05F3-F8FB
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

// uses-cert: stamp GOLD C30F-181C-0C1F-B275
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

// uses-cert: stamp GOLD 08EA-38BE-8DC8-BA9B
void ScanRunner::cancel()
{
    if (job_ == nullptr) {
        return;
    }
    job_->abort();
    conclude(ScanStep::Failed);
}

// uses-cert: stamp GOLD F99B-8B08-3ED2-4B4F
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

// uses-cert: stamp GOLD 5879-0FA4-57AC-57FE
void ScanRunner::drop()
{
    if (job_ != nullptr) {
        before_.reset();
        conclude(ScanStep::Failed);
    }
}

// uses-cert: stamp GOLD 2D6C-AA80-CCD1-8B92
ScanActivity ScanRunner::activity() const noexcept
{
    return job_ == nullptr ? ScanActivity::Idle : ScanActivity::Running;
}

// uses-cert: stamp GOLD FD63-02C0-363C-852C
RadioStatus ScanRunner::prepare(const ScanRequest& request)
{
    if (request.band == Band::Dab) {
        return context_.radio.band.ensureDabPlan();
    }
    return context_.radio.band.ensure(Band::Fm);
}

// uses-cert: stamp GOLD BF4B-AA27-70CA-A0F1
void ScanRunner::conclude(ScanStep step)
{
    const ScanOutcome outcome = outcomeOf(step, job_->tally());
    job_ = nullptr;
    giveBack(outcome);
    // Published last: who waits for the end finds the radio back.
    context_.box.finish(outcome);
}

// uses-cert: stamp GOLD 4BAB-8919-AB87-617F
void ScanRunner::giveBack(const ScanOutcome& outcome)
{
    if (!before_) {
        return;
    }
    const bool stays =
        outcome.state == ScanState::Done && outcome.tally.match.has_value() &&
        (kind_ == ScanKind::Seek || kind_ == ScanKind::Find);
    if (!stays) {
        static_cast<void>(desk_.restore(*before_));
    }
    before_.reset();
    if (kind_ != ScanKind::Seek) {
        setMute(AudioMute::Unmuted);
    }
}

// uses-cert: stamp GOLD 8CF1-3B1D-C2FE-A788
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
