// uses-cert: stamp-file GOLD 8865-C52E-CDD0-8F73
/// @file
/// The collection of the stations.

#include "radio/fm_hit_job.hpp"

#include "radio/found_fm.hpp"

namespace radio {

namespace {

/// Whether the measure is a station for the list.
// uses-cert: stamp GOLD 248A-2684-A3CB-91F8
bool isStation(const FmSignal& signal) noexcept
{
    return signal.validity == SignalValidity::Valid &&
           signal.rssi.dbuv >= kScanMinRssiDbuv &&
           signal.snr.value() >= kScanMinSnrDb;
}

}  // namespace

// uses-cert: stamp GOLD ECD8-BA71-2DDF-AD00
FmHitJob::FmHitJob(const ScanContext& context,
                   const ScanRequest& request) noexcept
    : context_(context),
      link_(context.radio.fmLink),
      budget_{context.clock.now() + request.budget}
{
}

// uses-cert: stamp GOLD D27C-E423-3125-E31A
StepStatus FmHitJob::step()
{
    if (budget_.isSpent(context_.clock.now())) {
        abort();
        return end(ScanStep::Partial);
    }
    if (phase_ == Phase::Bottom) {
        return tuneBottom();
    }
    return phase_ == Phase::Ask ? ask() : watch();
}

// uses-cert: stamp GOLD 8177-0B91-F32C-0D45
void FmHitJob::abort() noexcept
{
    if (phase_ == Phase::Watch) {
        static_cast<void>(link_.cancel());
    }
}

// uses-cert: stamp GOLD F959-4E46-F3EE-D1BF
ScanTally FmHitJob::tally() const noexcept
{
    return {.steps = merge_.count()};
}

// uses-cert: stamp GOLD 3010-80D5-F054-3454
StepStatus FmHitJob::tuneBottom()
{
    FmReceiver& tuner = context_.radio.tuners.fm();
    const auto bottom =
        FmFrequency::make(core::Frequency<core::kHz>{kFmBandBottomKhz});
    if (!tuner.tune(*bottom) || !tuner.signal()) {
        return ScanStep::Failed;
    }
    consider(*tuner.signal());
    phase_ = Phase::Ask;
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD DDA6-22AA-6F2C-13D6
StepStatus FmHitJob::ask()
{
    // The seek leaves the station without a tune of the receiver.
    context_.radio.tuners.fm().forgetProgramme();
    if (!link_.begin(SeekWay::Up, SeekWrap::Halt)) {
        return ScanStep::Failed;
    }
    phase_ = Phase::Watch;
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD F7D0-1A5D-929C-52DB
StepStatus FmHitJob::watch()
{
    const auto reading = link_.read();
    if (!reading) {
        return ScanStep::Failed;
    }
    if (reading->phase == SeekPhase::Running) {
        context_.delay.wait(kScanPollPeriod);
        return ScanStep::Continue;
    }
    consider(reading->signal);
    phase_ = Phase::Ask;
    return reading->reach == SeekReach::BandEnd ? end(ScanStep::Done)
                                                : ScanStep::Continue;
}

// uses-cert: stamp GOLD FF3F-5D0B-0DCE-0918
void FmHitJob::consider(const FmSignal& signal)
{
    context_.box.progress(
        bandShare(signal.frequency, kScanCollectPercent));
    auto station = foundOf(signal);
    if (!station || !isStation(signal)) {
        return;
    }
    // A failed read leaves the station without a PI: it is listed anyway.
    static_cast<void>(context_.identity.pollRds());
    station->programId = context_.identity.programId();
    merge_.take(*station, context_.box);
}

// uses-cert: stamp GOLD 05E4-CEA6-24C2-A6C5
StepStatus FmHitJob::end(ScanStep how)
{
    merge_.flush(context_.box);
    return how;
}

}  // namespace radio
