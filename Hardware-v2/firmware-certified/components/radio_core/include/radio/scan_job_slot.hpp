// uses-cert: stamp-file GOLD 2AE6-517E-670C-4C78
/// @file
/// The storage of the one job that runs.
#pragma once

#include <variant>

#include "radio/dab_sweep_job.hpp"
#include "radio/fm_scan_job.hpp"
#include "radio/scan_job.hpp"
#include "radio/seek_job.hpp"

namespace radio {

/// Builds the job of a request in place: no allocation.
// uses-cert: stamp GOLD 58B6-57CD-0E4D-7C6C
class ScanJobSlot final : public IScanJobFactory {
public:
    /// The context must outlive the slot.
    explicit ScanJobSlot(const ScanContext& context) noexcept;

    /// See the interface.
    [[nodiscard]] IScanJob* make(const ScanRequest& request) override;

private:
    ScanContext context_;
    std::variant<std::monostate, SeekJob, FmScanJob, DabSweepJob> job_{};
};

}  // namespace radio
