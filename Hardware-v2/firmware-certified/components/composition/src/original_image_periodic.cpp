// uses-cert: stamp-file GOLD 520E-879C-F5A2-7E43
/// @file
/// The turn of the periodic task.

#include "composition/original_image_periodic.hpp"

namespace composition {

// uses-cert: stamp GOLD A589-2E95-64DD-B269
void OriginalImagePeriodic::tick(core::Instant<core::ms> now)
{
    if (!job_.pending() || (last_ && now - *last_ < kOriginalRetryWait)) {
        return;
    }
    if (slot_.submitJob(job_)) {
        last_ = now;
    }
}

}  // namespace composition
