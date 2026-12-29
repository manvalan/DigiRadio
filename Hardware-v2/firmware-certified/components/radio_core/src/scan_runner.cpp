// uses-cert: stamp-file GOLD B67B-BB89-DCA9-1CA5
/// @file
/// The runner of the long operations.

#include "radio/scan_runner.hpp"

#include <utility>

#include "radio/chip_mute.hpp"
#include "radio/scan_constants.hpp"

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

/// The fault of a band that did not boot: no channel, no chip command.
// uses-cert: stamp GOLD 00A0-4FC3-1671-9E99
ScanFault bandFaultOf(RadioError error) noexcept
{
    return {.frequency = core::Frequency<core::kHz>{0},
            .command = kBandChangeFaultCommand,
            .error = error};
}

/// The tally of the job, with the fault that ended it when there is one.
// uses-cert: stamp GOLD DF08-7E2E-0A50-991C
ScanTally withFault(ScanTally tally, const std::optional<ScanFault>& fault)
{
    if (fault) {
        tally.fault = fault;
    }
    return tally;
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

// uses-cert: stamp GOLD D119-75C5-10EB-B2F2
ScanRunner::ScanRunner(const ScanContext& context,
                       IScanJobFactory& jobs) noexcept
    : context_(context),
      jobs_(jobs),
      desk_(context.radio, context.delay)
{
}

// uses-cert: stamp GOLD FE78-9F18-309B-98A6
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

// uses-cert: stamp GOLD F2B2-A039-7A2C-7B6E
RadioStatus ScanRunner::advance()
{
    if (job_ == nullptr) {
        return {};
    }
    const RadioStatus ready = prepare();
    if (!ready) {
        // The views read a failure without a fault as a cancel.
        conclude(ScanStep::Failed, bandFaultOf(ready.error()));
        return ready;
    }
    const ScanStep step = job_->step();
    if (step != ScanStep::Continue) {
        conclude(step);
    }
    return {};
}

// uses-cert: stamp GOLD 4947-B7C7-FC7F-EB7A
void ScanRunner::cancel()
{
    if (job_ == nullptr) {
        return;
    }
    job_->abort();
    conclude(ScanStep::Failed);
}

// uses-cert: stamp GOLD D2E2-7CAC-C683-7BF9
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

// uses-cert: stamp GOLD 9CBA-ECB4-1466-7854
void ScanRunner::drop()
{
    if (job_ != nullptr) {
        before_.reset();
        conclude(ScanStep::Failed);
    }
}

// uses-cert: stamp GOLD 2D04-F046-81B5-40FF
ScanActivity ScanRunner::activity() const noexcept
{
    return job_ == nullptr ? ScanActivity::Idle : ScanActivity::Running;
}

// uses-cert: stamp GOLD 08AA-8225-BEBB-F566
void ScanRunner::beginPreparing(const ScanRequest& request)
{
    before_ = desk_.listening();
    kind_ = request.kind;
    // The band boots in the first turn: a boot of DAB takes seconds, and
    // the one who started the job is answered at once.
    preparing_ = request.band;
    context_.box.begin(request);
}

// uses-cert: stamp GOLD C646-38A0-0915-0FF4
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

// uses-cert: stamp GOLD E53B-3EAB-E49C-A04A
void ScanRunner::conclude(ScanStep step,
                          const std::optional<ScanFault>& fault)
{
    const ScanOutcome outcome =
        outcomeOf(step, withFault(job_->tally(), fault));
    job_ = nullptr;
    preparing_.reset();
    giveBack(outcome);
    // Published last: who waits for the end finds the radio back.
    context_.box.finish(outcome);
}

// uses-cert: stamp GOLD 036D-148E-5885-0FA0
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
