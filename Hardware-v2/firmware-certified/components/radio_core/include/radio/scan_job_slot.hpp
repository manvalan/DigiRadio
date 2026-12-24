// uses-cert: stamp-file GOLD A743-544F-066C-D27A
/// @file
/// The storage of the one job that runs.
#pragma once

#include <variant>

#include "radio/dab_sweep_job.hpp"
#include "radio/fm_scan_job.hpp"
#include "radio/scan_job.hpp"
#include "radio/seek_job.hpp"
#include "radio/spectrum_jobs.hpp"

namespace radio {

/// Builds the job of a request in place: no allocation.
// uses-cert: stamp GOLD 0E2D-B2F4-4A86-9278
class ScanJobSlot final : public IScanJobFactory {
public:
    /// The context must outlive the slot.
    explicit ScanJobSlot(const ScanContext& context) noexcept;

    /// See the interface.
    [[nodiscard]] IScanJob* make(const ScanRequest& request) override;

private:
    /// Every job: one lives at a time.
    using Jobs = std::variant<std::monostate, SeekJob, FmScanJob,
                              DabSweepJob, FmSpectrumJob, DabSpectrumJob>;

    /// Builds in place the job of a band.
    template <typename Fm, typename Dab>
    [[nodiscard]] IScanJob* byBand(const ScanRequest& request);

    ScanContext context_;
    Jobs job_{};
};

}  // namespace radio
