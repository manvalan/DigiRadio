// uses-cert: stamp-file GOLD 0580-7ABB-AA4B-12D9
/// @file
/// The job slot.

#include "radio/scan_job_slot.hpp"

namespace radio {

// uses-cert: stamp GOLD 41F5-737B-27F4-66B4
ScanJobSlot::ScanJobSlot(const ScanContext& context) noexcept
    : context_(context)
{
}

// uses-cert: stamp GOLD 9622-7E32-AED3-1421
IScanJob* ScanJobSlot::make(const ScanRequest& request)
{
    if (request.kind == ScanKind::Seek) {
        return &job_.emplace<SeekJob>(context_, request);
    }
    if (request.kind == ScanKind::Spectrum) {
        return byBand<FmSpectrumJob, DabSpectrumJob>(request);
    }
    if (request.kind == ScanKind::AntennaCurve) {
        return curve(request);
    }
    return byBand<FmScanJob, DabSweepJob>(request);
}

// uses-cert: stamp GOLD 4E00-FE68-3456-F83D
IScanJob* ScanJobSlot::curve(const ScanRequest& request)
{
    if (request.band != Band::Dab) {
        return nullptr;
    }
    return &job_.emplace<AntennaCurveJob>(context_, request);
}

template <typename Fm, typename Dab>
// uses-cert: stamp GOLD E77A-B428-9D23-4E8B
IScanJob* ScanJobSlot::byBand(const ScanRequest& request)
{
    if (request.band == Band::Fm) {
        return &job_.emplace<Fm>(context_, request);
    }
    return &job_.emplace<Dab>(context_, request);
}

}  // namespace radio
