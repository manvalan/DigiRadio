// uses-cert: stamp-file GOLD C3C5-970C-3E6F-0200
/// @file
/// The scan of the Band III channels and of their services.
#pragma once

#include <cstdint>
#include <optional>

#include "radio/dab_ensemble_reader.hpp"
#include "radio/scan_job.hpp"

namespace radio {

/// Tunes the channels of the plan one by one and lists the services of
/// each ensemble received well. A Find stops on the first service whose
/// label holds the name asked and plays it. Partial when the budget ends.
// uses-cert: stamp GOLD 9F31-75AE-0527-F8F2
class DabSweepJob final : public IScanJob {
public:
    /// The context must outlive the job.
    DabSweepJob(const ScanContext& context,
                const ScanRequest& request) noexcept;

    /// See the interface.
    [[nodiscard]] StepStatus step() override;

    /// Nothing runs on the chip between two turns.
    void abort() noexcept override;

    /// See the interface.
    [[nodiscard]] ScanTally tally() const noexcept override;

private:
    /// Where the sweep is.
    // uses-cert: stamp GOLD 5DD3-FB1B-95A3-F71A
    struct Cursor {
        /// Channel under way.
        std::size_t channel{0};
        /// Services added to the list so far.
        std::size_t listed{0};
        /// Set while the list of the channel is awaited.
        std::optional<core::Instant<core::ms>> since{};
    };

    /// Tunes the channel and judges its signal.
    [[nodiscard]] StepStatus open();

    /// Waits for the service list of the channel.
    [[nodiscard]] StepStatus await();

    /// Lists the services; ends the search when one has the name.
    [[nodiscard]] StepStatus publish(const ServiceList& list);

    /// Lists one service; whether a Find stops on it.
    [[nodiscard]] StepStatus take(const FoundDab& service);

    /// Moves to the next channel; Done past the last one.
    [[nodiscard]] StepStatus next();

    ScanContext context_;
    DabEnsembleReader ensemble_;
    ScanRequest request_;
    ScanBudget budget_;
    Cursor cursor_{};
    std::optional<std::size_t> match_{};
};

}  // namespace radio
