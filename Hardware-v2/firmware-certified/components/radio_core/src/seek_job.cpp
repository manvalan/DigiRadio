// uses-cert: stamp-file GOLD 526D-F0BB-0F5E-86F6
/// @file
/// The seek.

#include "radio/seek_job.hpp"

#include "radio/fm_constants.hpp"
#include "radio/found_fm.hpp"

namespace radio {

namespace {

/// Tunes the lowest channel when the chip has no tuned one.
// uses-cert: stamp GOLD 0399-1616-06B8-1D9C
RadioStatus ensureTuned(FmReceiver& tuner)
{
    if (tuner.signal()) {
        return {};
    }
    return tuner.tune(
        *FmFrequency::make(core::Frequency<core::kHz>{kFmBandBottomKhz}));
}

/// The channel the tuner is on; the bottom of the band when it has none.
// uses-cert: stamp GOLD A6A4-86C5-B528-F191
core::Frequency<core::kHz> channelOf(const FmReceiver& tuner) noexcept
{
    const auto signal = tuner.signal();
    return signal ? signal->frequency
                  : core::Frequency<core::kHz>{kFmBandBottomKhz};
}

}  // namespace

// uses-cert: stamp GOLD 61ED-E173-0587-6AEF
SeekJob::SeekJob(const ScanContext& context,
                 const ScanRequest& request) noexcept
    : context_(context),
      link_(context.radio.fmLink),
      budget_{context.clock.now() + request.budget},
      course_(request.way)
{
}

// uses-cert: stamp GOLD EE35-66F6-1B8F-43F0
StepStatus SeekJob::step()
{
    if (phase_ == Phase::Start) {
        return begin();
    }
    return phase_ == Phase::Ask ? ask() : watch();
}

// uses-cert: stamp GOLD 7247-200A-767D-FDA4
void SeekJob::abort() noexcept
{
    static_cast<void>(link_.cancel());
}

// uses-cert: stamp GOLD DE24-EE24-519E-71BE
ScanTally SeekJob::tally() const noexcept
{
    return {.steps = match_ ? 1U : 0U,
            .skipped = skips_.skipped(),
            .fault = skips_.lastFault(),
            .match = match_};
}

// uses-cert: stamp GOLD 5BE6-AD43-7398-9013
StepStatus SeekJob::begin()
{
    FmReceiver& tuner = context_.radio.tuners.fm();
    const RadioStatus tuned = ensureTuned(tuner);
    if (!tuned) {
        return skip(kOpFmTuneFreq, tuned.error());
    }
    course_.startAt(channelOf(tuner));
    phase_ = Phase::Ask;
    return ask();
}

// uses-cert: stamp GOLD 966A-0BDF-3AA5-061E
StepStatus SeekJob::ask()
{
    // The seek leaves the station without a tune.
    context_.radio.tuners.fm().forgetProgramme();
    const RadioStatus begun = link_.begin(course_.way(), SeekWrap::Wrap);
    if (!begun) {
        return skip(kOpFmSeekStart, begun.error());
    }
    phase_ = Phase::Watch;
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD D2B1-CABE-58E8-42FA
StepStatus SeekJob::watch()
{
    const auto reading = link_.read();
    if (!reading) {
        // The next seek starts from where the chip stands.
        phase_ = Phase::Ask;
        return skip(kOpFmRsqStatus, reading.error());
    }
    if (reading->phase == SeekPhase::BandLimit) {
        return ScanStep::Failed;
    }
    track(reading->signal.frequency);
    if (course_.isAround()) {
        abort();
        return ScanStep::Failed;
    }
    if (reading->phase == SeekPhase::Found) {
        return publish(reading->signal);
    }
    return follow();
}

// uses-cert: stamp GOLD FC11-8F1B-2CAF-9732
void SeekJob::track(core::Frequency<core::kHz> channel) noexcept
{
    if (channel != course_.at()) {
        skips_.noteRead();
    }
    course_.pass(channel);
}

// uses-cert: stamp GOLD 62D6-0BCD-45E9-FE6D
StepStatus SeekJob::follow()
{
    if (budget_.isSpent(context_.clock.now())) {
        abort();
        return ScanStep::Failed;
    }
    context_.delay.wait(kScanPollPeriod);
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD B62D-F154-A880-8AD1
StepStatus SeekJob::publish(const FmSignal& signal)
{
    const auto station = foundOf(signal);
    if (!station || !context_.radio.tuners.fm().refresh()) {
        return ScanStep::Failed;
    }
    context_.box.add(*station);
    match_ = 0;
    return ScanStep::Done;
}

// uses-cert: stamp GOLD 6834-761D-57C5-0081
StepStatus SeekJob::skip(std::uint8_t command, RadioError error)
{
    if (isOutOfReach(error)) {
        return ScanStep::Failed;
    }
    return skips_.noteRefusal({course_.at(), command, error});
}

}  // namespace radio
