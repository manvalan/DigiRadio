// uses-cert: stamp-file GOLD 772B-E652-6D38-6F3E
/// @file
/// The job slot.

#include "radio/scan_job_slot.hpp"

namespace radio {

// uses-cert: stamp GOLD A0EE-715B-9C26-2CDB
ScanJobSlot::ScanJobSlot(const ScanContext& context) noexcept
    : context_(context)
{
}

// uses-cert: stamp GOLD 6E4B-1C83-9D0C-09F7
IScanJob* ScanJobSlot::make(const ScanRequest& request)
{
    if (request.kind == ScanKind::Seek) {
        return &job_.emplace<SeekJob>(context_, request);
    }
    if (request.kind == ScanKind::Spectrum) {
        return byBand<FmSpectrumJob, DabSpectrumJob>(request);
    }
    return byBand<FmScanJob, DabSweepJob>(request);
}

template <typename Fm, typename Dab>
// uses-cert: stamp GOLD 9C94-76B1-3F9F-1B66
IScanJob* ScanJobSlot::byBand(const ScanRequest& request)
{
    if (request.band == Band::Fm) {
        return &job_.emplace<Fm>(context_, request);
    }
    return &job_.emplace<Dab>(context_, request);
}

}  // namespace radio
