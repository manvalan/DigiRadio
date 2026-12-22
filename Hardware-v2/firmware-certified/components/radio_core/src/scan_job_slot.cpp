// uses-cert: stamp-file GOLD F637-C39D-F580-1601
/// @file
/// The job slot.

#include "radio/scan_job_slot.hpp"

namespace radio {

// uses-cert: stamp GOLD 2044-0614-E6AC-BAEB
ScanJobSlot::ScanJobSlot(const ScanContext& context) noexcept
    : context_(context)
{
}

// uses-cert: stamp GOLD E6F5-54CB-D1B3-6956
IScanJob* ScanJobSlot::make(const ScanRequest& request)
{
    if (request.kind == ScanKind::Seek) {
        return &job_.emplace<SeekJob>(context_, request);
    }
    if (request.kind != ScanKind::Spectrum && request.band == Band::Fm) {
        return &job_.emplace<FmScanJob>(context_, request);
    }
    if (request.kind != ScanKind::Spectrum) {
        return &job_.emplace<DabSweepJob>(context_, request);
    }
    return nullptr;
}

}  // namespace radio
