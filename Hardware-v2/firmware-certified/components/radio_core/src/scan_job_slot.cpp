// uses-cert: stamp-file GOLD BA54-A8F4-723F-A3C4
/// @file
/// The job slot.

#include "radio/scan_job_slot.hpp"

namespace radio {

// uses-cert: stamp GOLD AA4B-7BAB-B9C8-EAE2
ScanJobSlot::ScanJobSlot(const ScanContext& context) noexcept
    : context_(context)
{
}

// uses-cert: stamp GOLD 5C64-CF1D-887D-A9DB
IScanJob* ScanJobSlot::make(const ScanRequest&)
{
    return nullptr;
}

}  // namespace radio
