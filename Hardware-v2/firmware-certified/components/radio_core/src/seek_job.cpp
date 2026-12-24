// uses-cert: stamp-file GOLD 9813-26BE-25D5-180D
/// @file
/// The seek.

#include "radio/seek_job.hpp"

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

}  // namespace

// uses-cert: stamp GOLD EAE4-4ACC-4A42-663F
SeekJob::SeekJob(const ScanContext& context,
                 const ScanRequest& request) noexcept
    : context_(context),
      link_(context.radio.fmLink),
      budget_{context.clock.now() + request.budget},
      way_(request.way)
{
}

// uses-cert: stamp GOLD F752-D44A-03E0-E841
StepStatus SeekJob::step()
{
    return phase_ == Phase::Start ? begin() : watch();
}

// uses-cert: stamp GOLD 6FA2-8127-DEEE-3B83
void SeekJob::abort() noexcept
{
    static_cast<void>(link_.cancel());
}

// uses-cert: stamp GOLD 67AF-7707-0862-0B9E
ScanTally SeekJob::tally() const noexcept
{
    return tally_;
}

// uses-cert: stamp GOLD A503-BD3A-1F6B-4E0E
StepStatus SeekJob::begin()
{
    const RadioStatus started =
        ensureTuned(context_.radio.tuners.fm()).and_then(
            [&] {
                // The seek leaves the station without a tune.
                context_.radio.tuners.fm().forgetProgramme();
                return link_.begin(way_, SeekWrap::Wrap);
            });
    phase_ = Phase::Seeking;
    return started ? ScanStep::Continue : ScanStep::Failed;
}

// uses-cert: stamp GOLD 4E73-C440-A2D4-6AC0
StepStatus SeekJob::watch()
{
    const auto reading = link_.read();
    if (!reading || reading->phase == SeekPhase::BandLimit) {
        return ScanStep::Failed;
    }
    if (reading->phase == SeekPhase::Found) {
        return publish(reading->signal);
    }
    if (budget_.isSpent(context_.clock.now())) {
        abort();
        return ScanStep::Failed;
    }
    context_.delay.wait(kScanPollPeriod);
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD 6AA4-2EF6-F61A-A837
StepStatus SeekJob::publish(const FmSignal& signal)
{
    const auto station = foundOf(signal);
    if (!station || !context_.radio.tuners.fm().refresh()) {
        return ScanStep::Failed;
    }
    context_.box.add(*station);
    tally_ = {.steps = 1, .match = 0};
    return ScanStep::Done;
}

}  // namespace radio
