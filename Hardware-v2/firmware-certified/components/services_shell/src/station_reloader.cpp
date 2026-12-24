// uses-cert: stamp-file GOLD EC16-EDEA-B413-6D40
/// @file
/// When a new load of the station list is due.

#include "svc_shell/station_reloader.hpp"

#include "svc_shell/services_shell_constants.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD 384B-5B5A-C314-DDCA
StationReloader::StationReloader(svc::IStationLoad& load) noexcept
    : load_(load)
{
}

// uses-cert: stamp GOLD 2F75-3167-A21E-7BBB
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
