// uses-cert: stamp-file GOLD B606-F71B-ECDE-3858
/// @file
/// The storage of the one job that runs.
#pragma once

#include "radio/scan_job.hpp"

namespace radio {

/// Builds the job of a request in place: no allocation.
// uses-cert: stamp GOLD EBEC-5BE5-64FE-A940
class ScanJobSlot final : public IScanJobFactory {
public:
    /// The context must outlive the slot.
    explicit ScanJobSlot(const ScanContext& context) noexcept;

    /// See the interface.
    [[nodiscard]] IScanJob* make(const ScanRequest& request) override;

private:
    ScanContext context_;
};

}  // namespace radio
