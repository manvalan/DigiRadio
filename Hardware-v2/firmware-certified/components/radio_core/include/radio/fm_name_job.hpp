// uses-cert: stamp-file GOLD 7F22-125E-16C3-7902
/// @file
/// The names of the listed FM stations, and the search for one.
#pragma once

#include <cstdint>
#include <optional>

#include "radio/name_order.hpp"
#include "radio/scan_job.hpp"

namespace radio {

/// Tunes the listed stations, strongest first, and reads their PS: without
/// RDS synchronism a station is left after kNameSyncWait, otherwise after
/// kNameWait. A Find stops, tuned, on the first station whose name holds
/// the one asked. Partial when the budget ends.
// uses-cert: stamp GOLD FCBC-1194-9411-0674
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
    // uses-cert: stamp GOLD 1E1F-9F93-4762-CCB6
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
};

}  // namespace radio
