// uses-cert: stamp-file GOLD B5C1-1893-397E-A9A9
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

// uses-cert: stamp GOLD 392D-0F58-12C1-B5DC
FmHitJob::FmHitJob(const ScanContext& context,
                   const ScanRequest& request) noexcept
    : context_(context),
      link_(context.radio.fmLink),
      budget_{context.clock.now() + request.budget}
{
}

// uses-cert: stamp GOLD 2CF2-2205-7BF7-4F80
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

// uses-cert: stamp GOLD 9C78-4C25-A599-E13A
void FmHitJob::abort() noexcept
{
    if (phase_ == Phase::Watch) {
        static_cast<void>(link_.cancel());
    }
}

// uses-cert: stamp GOLD D5AA-0061-BEA1-D8D0
ScanTally FmHitJob::tally() const noexcept
{
    return {.steps = merge_.count(), .skipped = skips_.skipped()};
}

// uses-cert: stamp GOLD 1C5F-9065-01C1-B668
StepStatus FmHitJob::tuneBottom()
{
    FmReceiver& tuner = context_.radio.tuners.fm();
    const auto bottom =
        FmFrequency::make(core::Frequency<core::kHz>{kFmBandBottomKhz});
    if (!tuner.tune(*bottom) || !tuner.signal()) {
        // Asked again at the next turn, within the limit.
        return skip();
    }
    consider(*tuner.signal());
    phase_ = Phase::Ask;
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD 9CAF-83A6-B23C-BB92
StepStatus FmHitJob::ask()
{
    // The seek leaves the station without a tune of the receiver.
    context_.radio.tuners.fm().forgetProgramme();
    if (!link_.begin(SeekWay::Up, SeekWrap::Halt)) {
        return skip();
    }
    phase_ = Phase::Watch;
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD D113-ECE4-346E-C82D
StepStatus FmHitJob::watch()
{
    const auto reading = link_.read();
    if (!reading) {
        // The next seek starts from where the chip stands.
        phase_ = Phase::Ask;
        return skip();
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

// uses-cert: stamp GOLD C57D-1720-C35C-F86F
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
    skips_.noteRead();
}

// uses-cert: stamp GOLD E05C-741A-AE82-5784
StepStatus FmHitJob::skip()
{
    const StepStatus after = skips_.noteRefusal();
    return after == ScanStep::Failed ? end(after) : after;
}

// uses-cert: stamp GOLD 9477-BE79-0027-F67C
StepStatus FmHitJob::end(ScanStep how)
{
    merge_.flush(context_.box);
    return skips_.verdict(how);
}

}  // namespace radio
