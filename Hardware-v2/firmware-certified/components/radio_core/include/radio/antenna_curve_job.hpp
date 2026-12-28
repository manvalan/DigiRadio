// uses-cert: stamp-file GOLD 9700-24A9-15B3-9AF6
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
// uses-cert: stamp GOLD 0C7E-CB73-C525-378B
struct CurveCursor {
    /// Place of the channel in the set of the request.
    std::size_t channel = 0;
    /// Capacitor of the next point.
    std::uint16_t capacitor = kCurveCapFirst;
    /// Points done, those of a dropped channel included.
    std::size_t points = 0;
    /// Whether the chip refused the next point once already.
    bool retried = false;
};

/// On each channel of the request, at most kCurveMaxChannels: a DAB tune
/// with each capacitor from kCurveCapFirst to kAntCapMax every
/// kCurveCapStep, then kCurveReads readings of TEST_GET_RSSI whose mean is
/// published as a point. One point a turn. A point the chip refuses is
/// tried again on the next turn; refused again, its channel is dropped
/// (tally().dropped, ScanSkips) and the curve goes on with the next one
/// (Architetto, 28/12 02:55). A chip out of reach ends the job. The runner
/// mutes the radio and gives back what played; the job changes no
/// property.
// uses-cert: stamp GOLD 026F-AAC4-A5F1-1E39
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

    /// Continue, to try the point again or after its channel is dropped,
    /// or the end.
    [[nodiscard]] StepStatus refused(const ScanFault& fault);

    /// Drops the channel of the point refused twice; its points left
    /// count as done.
    [[nodiscard]] StepStatus drop(const ScanFault& fault);

    /// Moves to the next point.
    [[nodiscard]] StepStatus next();

    /// Moves to the first point of the next channel.
    void nextChannel() noexcept;

    /// Publishes the progress: Continue, or the end after the last point.
    [[nodiscard]] StepStatus progressed();

    ScanContext context_;
    ScanBudget budget_;
    DabChannelSet channels_;
    std::size_t channelCount_;
    CurveCursor cursor_{};
    ScanSkips skips_{};
    DabChannelSet dropped_{};
};

}  // namespace radio
