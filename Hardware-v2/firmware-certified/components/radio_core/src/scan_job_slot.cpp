// uses-cert: stamp-file GOLD 079E-5130-17C9-AEF8
/// @file
/// The job slot.

#include "radio/scan_job_slot.hpp"

namespace radio {

// uses-cert: stamp GOLD 3E6D-3532-69F7-2F89
ScanJobSlot::ScanJobSlot(const ScanContext& context) noexcept
    : context_(context)
{
}

// uses-cert: stamp GOLD D717-B9E7-9015-3816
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
// uses-cert: stamp GOLD 2AB2-F8AB-F3DD-199F
IScanJob* ScanJobSlot::byBand(const ScanRequest& request)
{
    if (request.band == Band::Fm) {
        return &job_.emplace<Fm>(context_, request);
    }
    return &job_.emplace<Dab>(context_, request);
}

}  // namespace radio
