// uses-cert: stamp-file GOLD 66CC-F44F-18AB-2A6D
/// @file
/// The collection of the FM stations of the whole band.
#pragma once

#include <cstdint>

#include "radio/adjacent_merge.hpp"
#include "radio/fm_constants.hpp"
#include "radio/fm_seek_link.hpp"
#include "radio/scan_job.hpp"
#include "radio/scan_skips.hpp"

namespace radio {

/// Tunes the bottom of the band, then seeks up station by station to the
/// top. Lists those the chip holds valid with enough signal. Partial, with
/// what it has, when the budget ends. A command the chip refuses skips its
/// channel (ScanSkips); the limit of refusals in a row fails the job, with
/// what it listed kept.
// uses-cert: stamp GOLD 6AAE-09AB-27E2-1157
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

    /// Skips the channel of a refused command; ends the job at the limit.
    [[nodiscard]] StepStatus skip(std::uint8_t command, RadioError error);

    /// Publishes what is held back and ends with this answer.
    [[nodiscard]] StepStatus end(ScanStep how);

    ScanContext context_;
    FmSeekLink link_;
    ScanBudget budget_;
    AdjacentMerge merge_{};
    ScanSkips skips_{};
    /// The last channel looked at, where the next seek starts.
    core::Frequency<core::kHz> at_{kFmBandBottomKhz};
    Phase phase_ = Phase::Bottom;
};

}  // namespace radio
