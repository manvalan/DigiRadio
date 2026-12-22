// uses-cert: stamp-file GOLD AD73-0C82-1318-1E84
/// @file
/// The measured points of a whole band.
#pragma once

#include <cstddef>

#include "radio/scan_job.hpp"

namespace radio {

/// Measures the FM band every kSpectrumFmStep, from the bottom to the top.
// uses-cert: stamp GOLD 9D7B-BD7B-BE72-70DC
class FmSpectrumJob final : public IScanJob {
public:
    /// The context must outlive the job.
    FmSpectrumJob(const ScanContext& context,
                  const ScanRequest& request) noexcept;

    /// See the interface.
    [[nodiscard]] StepStatus step() override;

    /// Nothing runs on the chip between two turns.
    // uses-cert: stamp GOLD 4063-D806-EA26-F379
    void abort() noexcept override {}

    /// See the interface.
    [[nodiscard]] ScanTally tally() const noexcept override;

private:
    ScanContext context_;
    ScanBudget budget_;
    std::size_t points_ = 0;
};

/// Measures every channel of the Band III plan.
// uses-cert: stamp GOLD 11A3-5A03-AA22-C453
class DabSpectrumJob final : public IScanJob {
public:
    /// The context must outlive the job.
    DabSpectrumJob(const ScanContext& context,
                   const ScanRequest& request) noexcept;

    /// See the interface.
    [[nodiscard]] StepStatus step() override;

    /// Nothing runs on the chip between two turns.
    // uses-cert: stamp GOLD 1CB6-C78B-0B94-542E
    void abort() noexcept override {}

    /// See the interface.
    [[nodiscard]] ScanTally tally() const noexcept override;

private:
    ScanContext context_;
    ScanBudget budget_;
    std::size_t channel_ = 0;
};

}  // namespace radio
