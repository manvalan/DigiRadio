// uses-cert: stamp-file GOLD A752-C74A-D84A-8BD3
/// @file
/// The storage of the one job that runs.
#pragma once

#include <variant>

#include "radio/fm_hit_job.hpp"
#include "radio/scan_job.hpp"
#include "radio/seek_job.hpp"

namespace radio {

/// Builds the job of a request in place: no allocation.
// uses-cert: stamp GOLD 7339-B85A-29DC-070E
class ScanJobSlot final : public IScanJobFactory {
public:
    /// The context must outlive the slot.
    explicit ScanJobSlot(const ScanContext& context) noexcept;

    /// See the interface.
    [[nodiscard]] IScanJob* make(const ScanRequest& request) override;

private:
    ScanContext context_;
    std::variant<std::monostate, SeekJob, FmHitJob> job_{};
};

}  // namespace radio
