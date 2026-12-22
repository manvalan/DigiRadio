// uses-cert: stamp-file GOLD 08DC-64E7-DDFE-1FDF
/// @file
/// The collection of the stations.

#include "radio/fm_hit_job.hpp"

#include "radio/found_fm.hpp"

namespace radio {

namespace {

/// Whether the measure is a station for the list.
// uses-cert: stamp GOLD F9E6-2885-D109-30B6
bool isStation(const FmSignal& signal) noexcept
{
    return signal.validity == SignalValidity::Valid &&
           signal.rssi.dbuv >= kScanMinRssiDbuv &&
           signal.snr.value() >= kScanMinSnrDb;
}

}  // namespace

// uses-cert: stamp GOLD 2686-BE66-5ED7-AC5D
FmHitJob::FmHitJob(const ScanContext& context,
                   const ScanRequest& request) noexcept
    : context_(context),
      link_(context.radio.fmLink),
      budget_{context.clock.now() + request.budget}
{
}

// uses-cert: stamp GOLD 745E-CC17-B19E-B64C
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

// uses-cert: stamp GOLD 4016-CC85-A8D7-1146
void FmHitJob::abort() noexcept
{
    if (phase_ == Phase::Watch) {
        static_cast<void>(link_.cancel());
    }
}

// uses-cert: stamp GOLD 1193-E92C-93C3-7632
ScanTally FmHitJob::tally() const noexcept
{
    return {.steps = merge_.count()};
}

// uses-cert: stamp GOLD 8449-9F86-37CA-834D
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

// uses-cert: stamp GOLD DA2F-F0D7-99C7-B0F3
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

// uses-cert: stamp GOLD 8032-FA1B-4132-7C58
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

// uses-cert: stamp GOLD A206-DA48-FDCA-41BB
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

// uses-cert: stamp GOLD F804-B8EE-0357-E208
StepStatus FmHitJob::end(ScanStep how)
{
    merge_.flush(context_.box);
    return how;
}

}  // namespace radio
