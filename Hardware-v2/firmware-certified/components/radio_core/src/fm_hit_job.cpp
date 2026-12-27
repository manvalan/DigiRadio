// uses-cert: stamp-file GOLD 1AEA-4DA5-4CE4-F842
/// @file
/// The collection of the stations.

#include "radio/fm_hit_job.hpp"

#include "radio/found_fm.hpp"

namespace radio {

namespace {

/// Whether the measure is a station for the list: valid, and above the
/// thresholds the seek obeys.
// uses-cert: stamp GOLD 1F25-0493-F781-667A
bool isStation(const FmSignal& signal) noexcept
{
    return signal.validity == SignalValidity::Valid &&
           signal.rssi.dbuv >= kFmSeekRssiDbuv &&
           signal.snr.value() >= kFmSeekSnrDb;
}

}  // namespace

// uses-cert: stamp GOLD 2D8A-0D80-45CD-286E
FmHitJob::FmHitJob(const ScanContext& context,
                   const ScanRequest& request) noexcept
    : context_(context),
      link_(context.radio.fmLink),
      budget_{context.clock.now() + request.budget}
{
}

// uses-cert: stamp GOLD 0D62-081B-EAE6-38F6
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

// uses-cert: stamp GOLD C83D-0388-4BEE-B835
void FmHitJob::abort() noexcept
{
    if (phase_ == Phase::Watch) {
        static_cast<void>(link_.cancel());
    }
}

// uses-cert: stamp GOLD 6D59-F2F5-5247-5ED5
ScanTally FmHitJob::tally() const noexcept
{
    return {.steps = merge_.count(),
            .skipped = skips_.skipped(),
            .fault = skips_.lastFault()};
}

// uses-cert: stamp GOLD 7ACE-2FAD-A2F3-7855
StepStatus FmHitJob::tuneBottom()
{
    FmReceiver& tuner = context_.radio.tuners.fm();
    const auto bottom =
        FmFrequency::make(core::Frequency<core::kHz>{kFmBandBottomKhz});
    // Either is asked again at the next turn, within the limit.
    const RadioStatus tuned = tuner.tune(*bottom);
    if (!tuned) {
        return skip(kOpFmTuneFreq, tuned.error());
    }
    const auto signal = tuner.signal();
    if (!signal) {
        return skip(kOpFmRsqStatus, RadioError::NotReady);
    }
    consider(*signal);
    phase_ = Phase::Ask;
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD A941-B60B-A193-B4E9
StepStatus FmHitJob::ask()
{
    // The seek leaves the station without a tune of the receiver.
    context_.radio.tuners.fm().forgetProgramme();
    const RadioStatus begun = link_.begin(SeekWay::Up, SeekWrap::Halt);
    if (!begun) {
        return skip(kOpFmSeekStart, begun.error());
    }
    phase_ = Phase::Watch;
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD 401E-08E1-A67E-3639
StepStatus FmHitJob::watch()
{
    const auto reading = link_.read();
    if (!reading) {
        // The next seek starts from where the chip stands.
        phase_ = Phase::Ask;
        return skip(kOpFmRsqStatus, reading.error());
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

// uses-cert: stamp GOLD D43F-8BD7-F35D-65BB
void FmHitJob::consider(const FmSignal& signal)
{
    at_ = signal.frequency;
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

// uses-cert: stamp GOLD C5EB-3A89-BB90-285A
StepStatus FmHitJob::skip(std::uint8_t command, RadioError error)
{
    const StepStatus after = skips_.noteRefusal({at_, command, error});
    return after == ScanStep::Failed ? end(after) : after;
}

// uses-cert: stamp GOLD 7CE0-09BD-0159-0608
StepStatus FmHitJob::end(ScanStep how)
{
    merge_.flush(context_.box);
    return skips_.verdict(how);
}

}  // namespace radio
