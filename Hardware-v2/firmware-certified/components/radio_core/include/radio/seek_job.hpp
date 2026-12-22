// uses-cert: stamp-file GOLD 3750-AE33-CDBA-E697
/// @file
/// The seek to the next station.
#pragma once

#include <cstdint>

#include "radio/fm_seek_link.hpp"
#include "radio/scan_job.hpp"

namespace radio {

/// Seeks once, in one way, round the band. Done with the station in the
/// list; Failed when there is none, when the chip fails or when the budget
/// of the request ends, after aborting the seek.
// uses-cert: stamp GOLD 5D6B-CCEC-8CD7-E49D
class SeekJob final : public IScanJob {
public:
    /// The context must outlive the job.
    SeekJob(const ScanContext& context, const ScanRequest& request) noexcept;

    /// See the interface.
    [[nodiscard]] StepStatus step() override;

    /// See the interface.
    void abort() noexcept override;

    /// See the interface.
    [[nodiscard]] ScanTally tally() const noexcept override;

private:
    /// Whether the chip has been asked to seek.
    enum class Phase : std::uint8_t { Start, Seeking };

    /// Tunes the bottom of the band when nothing is tuned, then seeks.
    [[nodiscard]] StepStatus begin();

    /// Looks at the seek.
    [[nodiscard]] StepStatus watch();

    /// Publishes the station the chip stopped on.
    [[nodiscard]] StepStatus publish(const FmSignal& signal);

    ScanContext context_;
    FmSeekLink link_;
    ScanBudget budget_;
    SeekWay way_;
    ScanTally tally_{};
    Phase phase_ = Phase::Start;
};

}  // namespace radio
