// uses-cert: stamp-file GOLD 536F-7E12-6C74-B79D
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

// uses-cert: stamp GOLD 6F3F-1F32-2D7F-A107
AntennaCurveJob::AntennaCurveJob(const ScanContext& context,
                                 const ScanRequest& request) noexcept
    : context_(context),
      budget_{context.clock.now() + request.budget},
      channels_(request.targets.channels),
      channelCount_(
          std::min(request.targets.channels.count(), kCurveMaxChannels))
{
}

// uses-cert: stamp GOLD 472A-01B9-E2EA-35D2
StepStatus AntennaCurveJob::step()
{
    if (budget_.isSpent(context_.clock.now())) {
        return ScanStep::Partial;
    }
    if (cursor_.channel >= channelCount_) {
        return skips_.verdict(ScanStep::Done);
    }
    // Below channelCount_ the set holds the channel.
    return measure(*channels_.at(cursor_.channel));
}

// uses-cert: stamp GOLD 7E5E-FBC3-84AB-49B0
ScanTally AntennaCurveJob::tally() const noexcept
{
    // No point is skipped: each is read, or its channel is dropped.
    return {.steps = cursor_.points,
            .fault = skips_.lastFault(),
            .dropped = dropped_};
}

// uses-cert: stamp GOLD 6F3B-26EE-AB03-D24D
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
    return next();
}

// uses-cert: stamp GOLD 8006-84BB-CD9B-6E21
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

// uses-cert: stamp GOLD 0CD4-A451-2E10-D6EF
StepStatus AntennaCurveJob::refused(const ScanFault& fault)
{
    if (isOutOfReach(fault.error)) {
        // Noted all the same: the fault tells a failed chip from a cancel.
        static_cast<void>(skips_.noteRefusal(fault));
        return ScanStep::Failed;
    }
    if (!cursor_.retried) {
        // The same point on the next turn.
        cursor_.retried = true;
        return ScanStep::Continue;
    }
    return drop(fault);
}

// uses-cert: stamp GOLD D0CC-C647-DF4A-443D
StepStatus AntennaCurveJob::drop(const ScanFault& fault)
{
    dropped_.add(*channels_.at(cursor_.channel));
    cursor_.points +=
        (kAntCapMax - cursor_.capacitor) / kCurveCapStep + 1;
    nextChannel();
    if (skips_.noteRefusal(fault) == ScanStep::Failed) {
        return ScanStep::Failed;
    }
    return progressed();
}

// uses-cert: stamp GOLD 70A0-44DA-C96E-A683
StepStatus AntennaCurveJob::next()
{
    ++cursor_.points;
    cursor_.retried = false;
    cursor_.capacitor += kCurveCapStep;
    if (cursor_.capacitor > kAntCapMax) {
        nextChannel();
    }
    return progressed();
}

// uses-cert: stamp GOLD BA60-E921-EA1C-7BEB
void AntennaCurveJob::nextChannel() noexcept
{
    cursor_.capacitor = kCurveCapFirst;
    cursor_.retried = false;
    ++cursor_.channel;
}

// uses-cert: stamp GOLD 9796-ED95-486B-4BA6
StepStatus AntennaCurveJob::progressed()
{
    context_.box.progress(shareOf(
        cursor_.points, channelCount_ * kCurvePointsPerChannel));
    if (cursor_.channel < channelCount_) {
        return ScanStep::Continue;
    }
    return skips_.verdict(ScanStep::Done);
}

}  // namespace radio
