// uses-cert: stamp-file GOLD B7CC-59C8-7D99-03FD
/// @file
/// When a new load of the station list is due.

#include "svc_shell/station_reloader.hpp"

#include "svc_shell/services_shell_constants.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD D4FF-2F22-2C05-20F5
StationReloader::StationReloader(svc::IStationLoad& load) noexcept
    : load_(load)
{
}

// uses-cert: stamp GOLD 5089-A7BF-2B63-1244
void StationReloader::tick(core::Instant<core::ms> now)
{
    if (load_.condition() != svc::StationListCondition::NotLoaded) {
        return;
    }
    if (last_ && now - *last_ < kStationsReloadPeriod) {
        return;
    }
    last_ = now;
    // A failure leaves the list NotLoaded, so a later tick tries again.
    static_cast<void>(load_.load());
}

}  // namespace svc_shell
