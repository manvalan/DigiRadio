// uses-cert: stamp-file GOLD 743C-4016-05D0-0C6D
/// @file
/// The runner of the long operations.

#include "radio/scan_runner.hpp"

#include "radio/audio_properties.hpp"
#include "radio/si_command.hpp"

namespace radio {

namespace {

/// What an ended job publishes.
// uses-cert: stamp GOLD 8DC4-DD4D-C884-4017
ScanOutcome outcomeOf(ScanStep step, const ScanTally& tally) noexcept
{
    return {.state = step == ScanStep::Failed ? ScanState::Failed
                                              : ScanState::Done,
            .completeness = step == ScanStep::Partial
                                ? ScanCompleteness::Incomplete
                                : ScanCompleteness::Complete,
            .tally = tally};
}

}  // namespace

// uses-cert: stamp GOLD EF48-44D3-5FF1-D2E2
ScanRunner::ScanRunner(const ScanContext& context,
                       IScanJobFactory& jobs) noexcept
    : context_(context),
      jobs_(jobs),
      desk_(context.radio, context.delay)
{
}

// uses-cert: stamp GOLD B340-CBF4-1C54-C51E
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

// uses-cert: stamp GOLD 7FD2-6E8F-28E4-29D7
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

// uses-cert: stamp GOLD 765D-D857-8A97-D025
void ScanRunner::cancel()
{
    if (job_ == nullptr) {
        return;
    }
    job_->abort();
    conclude(ScanStep::Failed);
}

// uses-cert: stamp GOLD B19E-D7C5-1EA6-E456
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

// uses-cert: stamp GOLD A5EC-E7BF-4864-5446
void ScanRunner::drop()
{
    if (job_ != nullptr) {
        before_.reset();
        conclude(ScanStep::Failed);
    }
}

// uses-cert: stamp GOLD CA2B-4910-380E-1361
ScanActivity ScanRunner::activity() const noexcept
{
    return job_ == nullptr ? ScanActivity::Idle : ScanActivity::Running;
}

// uses-cert: stamp GOLD 35F9-F4FC-4DD0-A217
RadioStatus ScanRunner::prepare(const ScanRequest& request)
{
    if (request.band == Band::Dab) {
        return context_.radio.band.ensureDabPlan();
    }
    return context_.radio.band.ensure(Band::Fm);
}

// uses-cert: stamp GOLD 94CE-184D-A13E-A3C0
void ScanRunner::conclude(ScanStep step)
{
    const ScanOutcome outcome = outcomeOf(step, job_->tally());
    job_ = nullptr;
    giveBack(outcome);
    // Published last: who waits for the end finds the radio back.
    context_.box.finish(outcome);
}

// uses-cert: stamp GOLD C7BA-1B1F-E02E-87D0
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

// uses-cert: stamp GOLD 59F3-74A6-C937-5349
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
