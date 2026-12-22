// uses-cert: stamp-file GOLD 4C21-5090-69AB-E56D
/// @file
/// The storage of the one job that runs.
#pragma once

#include <variant>

#include "radio/scan_job.hpp"
#include "radio/seek_job.hpp"

namespace radio {

/// Builds the job of a request in place: no allocation.
// uses-cert: stamp GOLD 3DE0-1B45-4A77-3335
class ScanJobSlot final : public IScanJobFactory {
public:
    /// The context must outlive the slot.
    explicit ScanJobSlot(const ScanContext& context) noexcept;

    /// See the interface.
    [[nodiscard]] IScanJob* make(const ScanRequest& request) override;

private:
    ScanContext context_;
    std::variant<std::monostate, SeekJob> job_{};
};

}  // namespace radio
