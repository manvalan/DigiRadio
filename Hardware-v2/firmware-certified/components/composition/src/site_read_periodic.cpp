// uses-cert: stamp-file GOLD A593-D5A9-09FB-917E
/// @file
/// The turn of the periodic task.

#include "composition/site_read_periodic.hpp"

namespace composition {

/// The schedule is asked first: it reads memory only, while the state of the
/// image is read from the flash.
// uses-cert: stamp GOLD 0E9F-6C44-EEB3-CD68
void SiteReadPeriodic::tick(core::Instant<core::ms> now)
{
    if (schedule_.turnAt(now, parts_.job.outcome()) != SiteReadTurn::Submit ||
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
