// uses-cert: stamp-file GOLD 9874-7E83-CC41-1592
/// @file
/// The turn of the periodic task.

#include "composition/site_read_periodic.hpp"

namespace composition {

/// The schedule is asked first: it reads memory only, while the state of the
/// image is read from the flash.
// uses-cert: stamp GOLD 29EB-0C64-1EF2-4A18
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

// uses-cert: stamp GOLD 69A1-55B8-1A32-F21D
bool SiteReadPeriodic::canAsk() const
{
    return parts_.station.isConnected() &&
           parts_.image.runningState() == boot::BootImageState::PendingVerify;
}

}  // namespace composition
