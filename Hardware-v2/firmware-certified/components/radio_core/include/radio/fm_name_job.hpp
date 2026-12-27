// uses-cert: stamp-file GOLD 2576-89D9-5ED6-5C98
/// @file
/// The names of the listed FM stations, and the search for one.
#pragma once

#include <cstdint>
#include <optional>

#include "radio/name_order.hpp"
#include "radio/scan_job.hpp"
#include "radio/scan_skips.hpp"

namespace radio {

/// Tunes the listed stations, strongest first, and reads their PS: without
/// RDS synchronism a station is left after kNameSyncWait, otherwise after
/// kNameWait. A Find stops, tuned, on the first station whose name holds
/// the one asked. Partial when the budget ends. A station whose tune the
/// chip refuses keeps no name and is skipped (ScanSkips).
// uses-cert: stamp GOLD 9506-F67E-DD10-834E
class FmNameJob final : public IScanJob {
public:
    /// The context must outlive the job.
    FmNameJob(const ScanContext& context, const ScanRequest& request) noexcept;

    /// See the interface.
    [[nodiscard]] StepStatus step() override;

    /// Nothing runs on the chip between two turns.
    void abort() noexcept override;

    /// See the interface.
    [[nodiscard]] ScanTally tally() const noexcept override;

private:
    /// The place being read and since when.
    // uses-cert: stamp GOLD 91E7-49A2-F4D3-558D
    struct Visit {
        /// Place of the list.
        std::size_t place{0};
        /// When it was tuned.
        core::Instant<core::ms> since{core::Delay<core::ms>{0}};
    };

    /// Tunes the next station of the order.
    [[nodiscard]] StepStatus open();

    /// Looks for the name of the station being read.
    [[nodiscard]] StepStatus listen();

    /// Tunes the station at that place of the list and starts reading it.
    [[nodiscard]] StepStatus visit(std::size_t place, FmFrequency frequency);

    /// Skips the station whose tune was refused; ends the job at the limit.
    [[nodiscard]] StepStatus skip(const ScanFault& fault);

    /// Leaves the station, with the name it gave.
    [[nodiscard]] StepStatus leave(const StationText& name);

    /// Whether the wait for this station is over.
    [[nodiscard]] bool isOverdue() const;

    ScanContext context_;
    ScanRequest request_;
    ScanBudget budget_;
    std::optional<NameOrder> order_{};
    std::optional<Visit> visit_{};
    std::optional<std::size_t> match_{};
    ScanSkips skips_{};
};

}  // namespace radio
