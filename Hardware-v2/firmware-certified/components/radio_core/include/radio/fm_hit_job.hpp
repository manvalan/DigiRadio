// uses-cert: stamp-file GOLD 0D72-2D47-E642-0646
/// @file
/// The collection of the FM stations of the whole band.
#pragma once

#include <cstdint>

#include "radio/adjacent_merge.hpp"
#include "radio/fm_seek_link.hpp"
#include "radio/scan_job.hpp"

namespace radio {

/// Tunes the bottom of the band, then seeks up station by station to the
/// top. Lists those the chip holds valid with enough signal. Partial, with
/// what it has, when the budget ends.
// uses-cert: stamp GOLD D31B-7603-507D-9646
class FmHitJob final : public IScanJob {
public:
    /// The context must outlive the job.
    FmHitJob(const ScanContext& context, const ScanRequest& request) noexcept;

    /// See the interface.
    [[nodiscard]] StepStatus step() override;

    /// See the interface.
    void abort() noexcept override;

    /// See the interface.
    [[nodiscard]] ScanTally tally() const noexcept override;

private:
    /// What the next turn does.
    enum class Phase : std::uint8_t { Bottom, Ask, Watch };

    /// Tunes the lowest channel and looks at it.
    [[nodiscard]] StepStatus tuneBottom();

    /// Starts the next seek.
    [[nodiscard]] StepStatus ask();

    /// Looks at the seek.
    [[nodiscard]] StepStatus watch();

    /// Lists the station when it is worth it, and shows the progress.
    void consider(const FmSignal& signal);

    /// Publishes what is held back and ends with this answer.
    [[nodiscard]] StepStatus end(ScanStep how);

    ScanContext context_;
    FmSeekLink link_;
    ScanBudget budget_;
    AdjacentMerge merge_{};
    Phase phase_ = Phase::Bottom;
};

}  // namespace radio
