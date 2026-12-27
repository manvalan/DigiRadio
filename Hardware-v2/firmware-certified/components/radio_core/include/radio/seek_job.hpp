// uses-cert: stamp-file GOLD D6E1-9564-9099-DF09
/// @file
/// The seek to the next station.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "radio/fm_seek_link.hpp"
#include "radio/scan_job.hpp"
#include "radio/scan_skips.hpp"
#include "radio/seek_course.hpp"

namespace radio {

/// Seeks once, in one way, round the band. Done with the station in the
/// list. A command the chip refuses skips its point, as in the full scan
/// (ScanSkips): the seek starts again from where the chip stands, in the
/// same way. Failed when there is no station in one round of the band, at
/// the limit of refusals in a row, at once when the chip is out of reach,
/// and when the budget of the request ends, after aborting the seek.
// uses-cert: stamp GOLD 8E99-E15F-27C7-53C0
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
    /// What the next turn does.
    enum class Phase : std::uint8_t { Start, Ask, Watch };

    /// Tunes the bottom of the band when nothing is tuned, then seeks.
    [[nodiscard]] StepStatus begin();

    /// Starts a seek from where the chip stands.
    [[nodiscard]] StepStatus ask();

    /// Looks at the seek.
    [[nodiscard]] StepStatus watch();

    /// The chip was seen on this channel: a channel other than the last
    /// one ends the row of refusals.
    void track(core::Frequency<core::kHz> channel) noexcept;

    /// Waits for a seek that is still going, within the budget.
    [[nodiscard]] StepStatus follow();

    /// Publishes the station the chip stopped on.
    [[nodiscard]] StepStatus publish(const FmSignal& signal);

    /// Skips the point of a refused command; ends the seek at the limit,
    /// or at once when the chip is out of reach.
    [[nodiscard]] StepStatus skip(std::uint8_t command, RadioError error);

    ScanContext context_;
    FmSeekLink link_;
    ScanBudget budget_;
    SeekCourse course_;
    ScanSkips skips_{};
    std::optional<std::size_t> match_{};
    Phase phase_ = Phase::Start;
};

}  // namespace radio
