// uses-cert: stamp-file GOLD 12BD-946A-5C4A-66B9
/// @file
/// The job slot.

#include "radio/scan_job_slot.hpp"

namespace radio {

// uses-cert: stamp GOLD 7714-C575-CCFD-EB02
ScanJobSlot::ScanJobSlot(const ScanContext& context) noexcept
    : context_(context)
{
}

// uses-cert: stamp GOLD 696B-A4A7-0A22-A34D
IScanJob* ScanJobSlot::make(const ScanRequest& request)
{
    if (request.kind == ScanKind::Seek) {
        return &job_.emplace<SeekJob>(context_, request);
    }
    if (request.kind == ScanKind::Full && request.band == Band::Fm) {
        return &job_.emplace<FmHitJob>(context_, request);
    }
    return nullptr;
}

}  // namespace radio
