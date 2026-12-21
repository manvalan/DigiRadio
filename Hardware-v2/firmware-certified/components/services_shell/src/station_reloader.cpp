// uses-cert: stamp-file GOLD 5D8A-7C12-B94F-880A
/// @file
/// When a new load of the station list is due.

#include "svc_shell/station_reloader.hpp"

#include <cstdint>

#include "svc_shell/services_shell_constants.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD 0EEC-BAF0-FB4F-7658
StationReloader::StationReloader(svc::IStationLoad& load) noexcept
    : load_(load)
{
}

// uses-cert: stamp GOLD 5145-220C-6A28-9F79
void StationReloader::tick(std::uint32_t nowMs)
{
    if (load_.condition() != svc::StationListCondition::NotLoaded) {
        return;
    }
    // The unsigned difference stays right when the counter wraps.
    if (lastMs_ && nowMs - *lastMs_ < kStationsReloadPeriodMs) {
        return;
    }
    lastMs_ = nowMs;
    // A failure leaves the list NotLoaded, so a later tick tries again.
    static_cast<void>(load_.load());
}

}  // namespace svc_shell
