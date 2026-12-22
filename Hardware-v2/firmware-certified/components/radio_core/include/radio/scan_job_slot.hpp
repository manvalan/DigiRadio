// uses-cert: stamp-file GOLD 8FFF-547B-FA08-279E
/// @file
/// The storage of the one job that runs.
#pragma once

#include <variant>

#include "radio/fm_scan_job.hpp"
#include "radio/scan_job.hpp"
#include "radio/seek_job.hpp"

namespace radio {

/// Builds the job of a request in place: no allocation.
// uses-cert: stamp GOLD 3A88-639B-9822-1972
class ScanJobSlot final : public IScanJobFactory {
public:
    /// The context must outlive the slot.
    explicit ScanJobSlot(const ScanContext& context) noexcept;

    /// See the interface.
    [[nodiscard]] IScanJob* make(const ScanRequest& request) override;

private:
    ScanContext context_;
    std::variant<std::monostate, SeekJob, FmScanJob> job_{};
};

}  // namespace radio
