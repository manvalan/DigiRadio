// uses-cert: stamp-file GOLD 70F1-2A43-44FA-2925
/// @file
/// The turn of the periodic task.

#include "composition/site_read_periodic.hpp"

namespace composition {

/// The schedule is asked first: it reads memory only, while the state of the
/// image is read from the flash. The reads end with the trial.
// uses-cert: stamp GOLD 8466-6B13-440C-8F53
void SiteReadPeriodic::tick(core::Instant<core::ms> now)
{
    if (schedule_.turnAt(now) != SiteReadTurn::Submit ||
        !canAsk()) {
        return;
    }
    if (parts_.slot.submitJob(parts_.job)) {
        schedule_.submitted(now);
    }
}

// uses-cert: stamp GOLD 06D1-9C25-C0BD-41FC
bool SiteReadPeriodic::canAsk() const
{
    return parts_.station.isConnected() &&
           parts_.image.runningState() == boot::BootImageState::PendingVerify;
}

}  // namespace composition
