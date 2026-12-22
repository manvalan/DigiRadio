// uses-cert: stamp-file GOLD A389-1AEF-2F10-3DDB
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
// uses-cert: stamp GOLD 0B83-CB6D-275E-9CE8
core::Ratio<core::percent> shareOf(std::size_t done, std::size_t all) noexcept
{
    return core::Ratio<core::percent>{static_cast<std::int32_t>(
        done * kScanWholePercent / all)};
}

/// The point of a FM measure at the frequency asked.
// uses-cert: stamp GOLD 3712-8B73-60CB-9B08
SpectrumPoint fmPoint(core::Frequency<core::kHz> at,
                      const FmSignal& signal) noexcept
{
    return {.frequency = at,
            .rssi = SignalStrength{signal.rssiDbuv},
            .snr = signal.snr};
}

/// The point of a DAB channel.
// uses-cert: stamp GOLD F174-BDDD-9AED-393C
SpectrumPoint dabPoint(const DabChannel& channel,
                       const DabSignal& signal) noexcept
{
    return {.frequency = channel.frequency(),
            .channel = channel,
            .rssi = SignalStrength{signal.levels.rssi},
            .snr = signal.levels.snr,
            .dab = DabPointLevels{signal.levels.cnr, signal.fic.quality}};
}

}  // namespace

// uses-cert: stamp GOLD C00A-1616-23FC-88CD
FmSpectrumJob::FmSpectrumJob(const ScanContext& context,
                             const ScanRequest& request) noexcept
    : context_(context), budget_{context.clock.now() + request.budget}
{
}

// uses-cert: stamp GOLD BFB6-D14E-E1FA-F989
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

// uses-cert: stamp GOLD E209-A1BB-970F-FD16
ScanTally FmSpectrumJob::tally() const noexcept
{
    return {.steps = points_};
}

// uses-cert: stamp GOLD 26A2-1449-2B5A-C5CB
DabSpectrumJob::DabSpectrumJob(const ScanContext& context,
                               const ScanRequest& request) noexcept
    : context_(context), budget_{context.clock.now() + request.budget}
{
}

// uses-cert: stamp GOLD 7EB8-8805-8BA3-3DCB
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

// uses-cert: stamp GOLD D965-632A-65F2-4E35
ScanTally DabSpectrumJob::tally() const noexcept
{
    return {.steps = channel_};
}

}  // namespace radio
