// uses-cert: stamp-file GOLD 785C-9561-77BD-838F
/// @file
/// The storage of the one job that runs.
#pragma once

#include <variant>

#include "radio/antenna_curve_job.hpp"
#include "radio/crystal_job.hpp"
#include "radio/dab_sweep_job.hpp"
#include "radio/fm_scan_job.hpp"
#include "radio/scan_job.hpp"
#include "radio/seek_job.hpp"
#include "radio/spectrum_jobs.hpp"

namespace radio {

/// Builds the job of a request in place: no allocation.
// uses-cert: stamp GOLD 5688-9A64-2222-12AB
class ScanJobSlot final : public IScanJobFactory {
public:
    /// The context and the parts must outlive the slot.
    ScanJobSlot(const ScanContext& context,
                const CrystalJobParts& crystal) noexcept;

    /// See the interface.
    [[nodiscard]] IScanJob* make(const ScanRequest& request) override;

private:
    /// Every job: one lives at a time.
    using Jobs =
        std::variant<std::monostate, SeekJob, FmScanJob, DabSweepJob,
                     FmSpectrumJob, DabSpectrumJob, AntennaCurveJob,
                     CrystalJob>;

    /// Builds in place the curve of the antenna, which is DAB only.
    [[nodiscard]] IScanJob* curve(const ScanRequest& request);

    /// Builds in place the crystal job, which is FM only and needs its
    /// stations.
    [[nodiscard]] IScanJob* crystal(const ScanRequest& request);

    /// Builds in place the job of a band.
    template <typename Fm, typename Dab>
    [[nodiscard]] IScanJob* byBand(const ScanRequest& request);

    ScanContext context_;
    CrystalJobParts crystal_;
    Jobs job_{};
};

}  // namespace radio
