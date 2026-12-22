// uses-cert: stamp-file GOLD 1486-6FDC-A4D9-7304
/// @file
/// The job slot.

#include "radio/scan_job_slot.hpp"

namespace radio {

// uses-cert: stamp GOLD 6793-6139-004B-22A8
ScanJobSlot::ScanJobSlot(const ScanContext& context) noexcept
    : context_(context)
{
}

// uses-cert: stamp GOLD FFCB-1977-12EA-2519
IScanJob* ScanJobSlot::make(const ScanRequest& request)
{
    if (request.kind == ScanKind::Seek) {
        return &job_.emplace<SeekJob>(context_, request);
    }
    if (request.kind != ScanKind::Spectrum && request.band == Band::Fm) {
        return &job_.emplace<FmScanJob>(context_, request);
    }
    return nullptr;
}

}  // namespace radio
