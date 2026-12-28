// uses-cert: stamp-file GOLD D959-F393-231B-518B
/// @file
/// The curve of the DAB antenna: RSSI against the forced capacitor.
#pragma once

#include <cstddef>
#include <cstdint>

#include "radio/curve_constants.hpp"
#include "radio/scan_job.hpp"
#include "radio/scan_skips.hpp"

namespace radio {

/// Where a curve stands.
// uses-cert: stamp GOLD B31C-8D76-4161-2E85
struct CurveCursor {
    /// Place of the channel in the set of the request.
    std::size_t channel = 0;
    /// Capacitor of the next point.
    std::uint16_t capacitor = kCurveCapFirst;
    /// Points done, skipped ones included.
    std::size_t points = 0;
};

/// On each channel of the request, at most kCurveMaxChannels: a DAB tune
/// with each capacitor from kCurveCapFirst to kAntCapMax every
/// kCurveCapStep, then kCurveReads readings of TEST_GET_RSSI whose mean is
/// published as a point. One point a turn. A refused command skips its
/// point (ScanSkips); a chip out of reach ends the job. The runner mutes
/// the radio and gives back what played; the job changes no property.
// uses-cert: stamp GOLD 1842-4F26-4862-1287
class AntennaCurveJob final : public IScanJob {
public:
    /// The context must outlive the job.
    AntennaCurveJob(const ScanContext& context,
                    const ScanRequest& request) noexcept;

    /// See the interface.
    [[nodiscard]] StepStatus step() override;

    /// Nothing runs on the chip between two turns.
    // uses-cert: stamp GOLD 3BC2-54E7-6E10-3BED
    void abort() noexcept override {}

    /// See the interface.
    [[nodiscard]] ScanTally tally() const noexcept override;

private:
    /// Tunes the channel with the capacitor and reads its point.
    [[nodiscard]] StepStatus measure(DabChannel channel);

    /// The mean of kCurveReads readings of the tuned channel.
    [[nodiscard]] RadioResult<FineRssi> meanRssi();

    /// Continue, to skip the point of a refused command, or the end.
    [[nodiscard]] StepStatus refused(const ScanFault& fault);

    /// Moves to the next point and publishes the progress.
    [[nodiscard]] StepStatus next();

    ScanContext context_;
    ScanBudget budget_;
    DabChannelSet channels_;
    std::size_t channelCount_;
    CurveCursor cursor_{};
    ScanSkips skips_{};
};

}  // namespace radio
