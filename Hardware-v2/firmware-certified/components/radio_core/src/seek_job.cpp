// uses-cert: stamp-file GOLD F59D-253D-F629-EF4A
/// @file
/// The seek.

#include "radio/seek_job.hpp"

#include "radio/found_fm.hpp"

namespace radio {

namespace {

/// Tunes the lowest channel when the chip has no tuned one.
// uses-cert: stamp GOLD D9B2-B600-082F-BE15
RadioStatus ensureTuned(FmReceiver& tuner)
{
    if (tuner.signal()) {
        return {};
    }
    return tuner.tune(
        *FmFrequency::make(core::Frequency<core::kHz>{kFmBandBottomKhz}));
}

}  // namespace

// uses-cert: stamp GOLD B465-268F-511C-D0E8
SeekJob::SeekJob(const ScanContext& context,
                 const ScanRequest& request) noexcept
    : context_(context),
      link_(context.radio.fmLink),
      budget_{context.clock.now() + request.budget},
      way_(request.way)
{
}

// uses-cert: stamp GOLD 799C-6265-A2A4-416B
StepStatus SeekJob::step()
{
    return phase_ == Phase::Start ? begin() : watch();
}

// uses-cert: stamp GOLD 8D07-01EF-8869-26D2
void SeekJob::abort() noexcept
{
    static_cast<void>(link_.cancel());
}

// uses-cert: stamp GOLD B28D-FE4B-5342-93A8
ScanTally SeekJob::tally() const noexcept
{
    return tally_;
}

// uses-cert: stamp GOLD 8C82-A209-7C3A-8C0C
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

// uses-cert: stamp GOLD 5399-E451-9BAA-AEE3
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

// uses-cert: stamp GOLD FA0D-7179-7A55-B54A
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
