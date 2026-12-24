// uses-cert: stamp-file GOLD BB7A-FC61-1A2F-C674
/// @file
/// The two spectra.

#include "radio/spectrum_jobs.hpp"

#include "radio/fm_constants.hpp"

namespace radio {

namespace {

/// Points of the FM band, both ends included.
constexpr std::size_t kFmPoints =
    (kFmBandTopKhz - kFmBandBottomKhz) / kSpectrumFmStep.value() + 1;

static_assert(kFmPoints == kScanPointCapacity,
              "the list holds exactly the FM spectrum");

/// Share done of a number of points out of all.
// uses-cert: stamp GOLD B59E-9287-FEDF-4320
core::Ratio<core::percent> shareOf(std::size_t done, std::size_t all) noexcept
{
    return core::Ratio<core::percent>{static_cast<std::int32_t>(
        done * kScanWholePercent / all)};
}

/// The point of a FM measure at the frequency asked.
// uses-cert: stamp GOLD 982C-660A-18AB-1C18
SpectrumPoint fmPoint(core::Frequency<core::kHz> at,
                      const FmSignal& signal) noexcept
{
    return {.frequency = at,
            .rssi = signal.rssi,
            .snr = signal.snr};
}

/// The point of a DAB channel.
// uses-cert: stamp GOLD A8D8-81FB-CF2F-721B
SpectrumPoint dabPoint(const DabChannel& channel,
                       const DabSignal& signal) noexcept
{
    return {.frequency = channel.frequency(),
            .channel = channel,
            .rssi = signal.levels.rssi,
            .snr = signal.levels.snr,
            .dab = DabPointLevels{signal.levels.cnr, signal.fic.quality}};
}

}  // namespace

// uses-cert: stamp GOLD FAB7-CAAE-FC8D-E992
FmSpectrumJob::FmSpectrumJob(const ScanContext& context,
                             const ScanRequest& request) noexcept
    : context_(context), budget_{context.clock.now() + request.budget}
{
}

// uses-cert: stamp GOLD 2542-7E12-BECD-94E6
StepStatus FmSpectrumJob::step()
{
    if (budget_.isSpent(context_.clock.now())) {
        return ScanStep::Partial;
    }
    const core::Frequency<core::kHz> at{
        kFmBandBottomKhz +
        static_cast<std::int32_t>(points_) * kSpectrumFmStep.value()};
    FmReceiver& tuner = context_.radio.tuners.fm();
    if (!tuner.tune(*FmFrequency::make(at)) || !tuner.signal()) {
        return ScanStep::Failed;
    }
    context_.box.add(fmPoint(at, *tuner.signal()));
    context_.box.progress(shareOf(++points_, kFmPoints));
    return points_ < kFmPoints ? ScanStep::Continue : ScanStep::Done;
}

// uses-cert: stamp GOLD 1879-152D-BC4F-D629
ScanTally FmSpectrumJob::tally() const noexcept
{
    return {.steps = points_};
}

// uses-cert: stamp GOLD 9993-4D2A-659B-9BB6
DabSpectrumJob::DabSpectrumJob(const ScanContext& context,
                               const ScanRequest& request) noexcept
    : context_(context), budget_{context.clock.now() + request.budget}
{
}

// uses-cert: stamp GOLD 91CC-3D20-FE3E-D414
StepStatus DabSpectrumJob::step()
{
    if (budget_.isSpent(context_.clock.now())) {
        return ScanStep::Partial;
    }
    const auto channel = DabChannel::fromIndex(channel_);
    const RadioStatus tuned = context_.radio.tuners.tuneDab(*channel);
    const auto signal = context_.radio.tuners.dab().signal();
    if (!tuned && tuned.error() != RadioError::Timeout) {
        return ScanStep::Failed;
    }
    if (tuned && signal) {
        context_.box.add(dabPoint(*channel, *signal));
    }
    context_.box.progress(shareOf(++channel_, kDabChannelCount));
    return channel_ < kDabChannelCount ? ScanStep::Continue : ScanStep::Done;
}

// uses-cert: stamp GOLD 4D96-8EFB-3276-593C
ScanTally DabSpectrumJob::tally() const noexcept
{
    return {.steps = channel_};
}

}  // namespace radio
