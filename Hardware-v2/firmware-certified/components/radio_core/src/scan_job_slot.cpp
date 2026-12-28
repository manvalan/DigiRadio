// uses-cert: stamp-file GOLD 3FB2-EF90-8111-C2E9
/// @file
/// The job slot.

#include "radio/scan_job_slot.hpp"

namespace radio {

// uses-cert: stamp GOLD 53FB-697D-0075-ADC6
ScanJobSlot::ScanJobSlot(const ScanContext& context,
                         const CrystalJobParts& crystal) noexcept
    : context_(context), crystal_(crystal)
{
}

// uses-cert: stamp GOLD E4A7-3F32-CCED-910B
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
    if (request.kind == ScanKind::Crystal) {
        return crystal(request);
    }
    return byBand<FmScanJob, DabSweepJob>(request);
}

// uses-cert: stamp GOLD 87CB-A1FF-A17D-6EE2
IScanJob* ScanJobSlot::curve(const ScanRequest& request)
{
    if (request.band != Band::Dab) {
        return nullptr;
    }
    return &job_.emplace<AntennaCurveJob>(context_, request);
}

// uses-cert: stamp GOLD B048-26CF-EFFB-1D66
IScanJob* ScanJobSlot::crystal(const ScanRequest& request)
{
    if (request.band != Band::Fm || !request.targets.crystal) {
        return nullptr;
    }
    return &job_.emplace<CrystalJob>(context_, crystal_, request);
}

template <typename Fm, typename Dab>
// uses-cert: stamp GOLD 9ADF-9E09-F8C7-1119
IScanJob* ScanJobSlot::byBand(const ScanRequest& request)
{
    if (request.band == Band::Fm) {
        return &job_.emplace<Fm>(context_, request);
    }
    return &job_.emplace<Dab>(context_, request);
}

}  // namespace radio
