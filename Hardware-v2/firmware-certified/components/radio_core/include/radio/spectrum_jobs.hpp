// uses-cert: stamp-file GOLD E4DA-508D-373D-04C6
/// @file
/// The measured points of a whole band.
#pragma once

#include <cstddef>

#include "radio/scan_job.hpp"

namespace radio {

/// Measures the FM band every kSpectrumFmStep, from the bottom to the top.
// uses-cert: stamp GOLD 3174-ADBE-D455-4D62
class FmSpectrumJob final : public IScanJob {
public:
    /// The context must outlive the job.
    FmSpectrumJob(const ScanContext& context,
                  const ScanRequest& request) noexcept;

    /// See the interface.
    [[nodiscard]] StepStatus step() override;

    /// Nothing runs on the chip between two turns.
    // uses-cert: stamp GOLD 9C4D-C8C9-39C6-60A6
    void abort() noexcept override {}

    /// See the interface.
    [[nodiscard]] ScanTally tally() const noexcept override;

private:
    ScanContext context_;
    ScanBudget budget_;
    std::size_t points_ = 0;
};

/// Measures every channel of the Band III plan.
// uses-cert: stamp GOLD 326E-59FB-C1E3-9577
class DabSpectrumJob final : public IScanJob {
public:
    /// The context must outlive the job.
    DabSpectrumJob(const ScanContext& context,
                   const ScanRequest& request) noexcept;

    /// See the interface.
    [[nodiscard]] StepStatus step() override;

    /// Nothing runs on the chip between two turns.
    // uses-cert: stamp GOLD C6DB-63CA-87D0-30A1
    void abort() noexcept override {}

    /// See the interface.
    [[nodiscard]] ScanTally tally() const noexcept override;

private:
    ScanContext context_;
    ScanBudget budget_;
    std::size_t channel_ = 0;
};

}  // namespace radio
