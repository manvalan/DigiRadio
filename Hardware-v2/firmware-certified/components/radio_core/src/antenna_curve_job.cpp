// uses-cert: stamp-file GOLD C67C-0D36-E21F-83FC
/// @file
/// The curve of the DAB antenna.

#include "radio/antenna_curve_job.hpp"

#include <algorithm>

#include "radio/dab_constants.hpp"
#include "radio/radio_constants.hpp"
#include "radio/scan_share.hpp"
#include "radio/test_rssi.hpp"

namespace radio {

namespace {

/// The published point of a channel tuned with a capacitor.
// uses-cert: stamp GOLD EF55-41B1-132E-552E
SpectrumPoint curvePoint(DabChannel channel, AntennaCapacitor capacitor,
                         FineRssi rssi) noexcept
{
    const auto dbuv = static_cast<std::int8_t>(rssi.q8 / kFineRssiPerDb);
    return {.frequency = channel.frequency(),
            .channel = channel,
            .rssi = SignalStrength{dbuv},
            .curve = CurveReading{capacitor, rssi}};
}

}  // namespace

// uses-cert: stamp GOLD 97E0-AE72-D4E1-E8F5
AntennaCurveJob::AntennaCurveJob(const ScanContext& context,
                                 const ScanRequest& request) noexcept
    : context_(context),
      budget_{context.clock.now() + request.budget},
      channels_(request.targets.channels),
      channelCount_(
          std::min(request.targets.channels.count(), kCurveMaxChannels))
{
}

// uses-cert: stamp GOLD 0AA4-FC33-2B7E-5224
StepStatus AntennaCurveJob::step()
{
    if (budget_.isSpent(context_.clock.now())) {
        return ScanStep::Partial;
    }
    if (cursor_.channel >= channelCount_) {
        return skips_.verdict(ScanStep::Done);
    }
    // Below channelCount_ the set holds the channel.
    const StepStatus measured = measure(*channels_.at(cursor_.channel));
    return measured == ScanStep::Continue ? next() : measured;
}

// uses-cert: stamp GOLD 83CC-379F-21BB-FC13
ScanTally AntennaCurveJob::tally() const noexcept
{
    return {.steps = cursor_.points,
            .skipped = skips_.skipped(),
            .fault = skips_.lastFault()};
}

// uses-cert: stamp GOLD 3443-9331-07E0-95C0
StepStatus AntennaCurveJob::measure(DabChannel channel)
{
    const AntennaCapacitor capacitor =
        *AntennaCapacitor::make(cursor_.capacitor);
    const RadioStatus tuned =
        context_.radio.tuners.tuneDab(channel, capacitor);
    if (!tuned) {
        return refused({channel.frequency(), kOpDabTuneFreq, tuned.error()});
    }
    const auto rssi = meanRssi();
    if (!rssi) {
        return refused({channel.frequency(), kOpTestGetRssi, rssi.error()});
    }
    skips_.noteRead();
    context_.box.add(curvePoint(channel, capacitor, *rssi));
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD 2506-0EB2-B0A9-A41C
RadioResult<FineRssi> AntennaCurveJob::meanRssi()
{
    std::int32_t sum = 0;
    for (std::size_t read = 0; read < kCurveReads; ++read) {
        context_.delay.wait(kCurveReadPause);
        const auto rssi = readTestRssi(context_.radio.dabLink);
        if (!rssi) {
            return std::unexpected(rssi.error());
        }
        sum += rssi->q8;
    }
    return FineRssi{static_cast<std::int16_t>(
        sum / static_cast<std::int32_t>(kCurveReads))};
}

// uses-cert: stamp GOLD 651F-9EED-72D4-8825
StepStatus AntennaCurveJob::refused(const ScanFault& fault)
{
    if (isOutOfReach(fault.error)) {
        // Noted all the same: the fault tells a failed chip from a cancel.
        static_cast<void>(skips_.noteRefusal(fault));
        return ScanStep::Failed;
    }
    return skips_.noteRefusal(fault);
}

// uses-cert: stamp GOLD AC65-ABDC-9271-CD9D
StepStatus AntennaCurveJob::next()
{
    ++cursor_.points;
    cursor_.capacitor += kCurveCapStep;
    if (cursor_.capacitor > kAntCapMax) {
        cursor_.capacitor = kCurveCapFirst;
        ++cursor_.channel;
    }
    context_.box.progress(shareOf(
        cursor_.points, channelCount_ * kCurvePointsPerChannel));
    if (cursor_.channel < channelCount_) {
        return ScanStep::Continue;
    }
    return skips_.verdict(ScanStep::Done);
}

}  // namespace radio
