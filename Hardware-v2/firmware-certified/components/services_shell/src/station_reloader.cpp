// uses-cert: stamp-file GOLD D99B-A104-501C-F44D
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

// uses-cert: stamp GOLD C89B-6D2B-8F9E-1EF8
void StationReloader::tick(std::uint32_t nowMs)
{
    if (load_.condition() != svc::StationListCondition::NotLoaded) {
        return;
    }
    // The unsigned difference stays right when the counter wraps.
    if (lastMs_ &&
        core::Delay<core::ms>{nowMs - *lastMs_} < kStationsReloadPeriod) {
        return;
    }
    lastMs_ = nowMs;
    // A failure leaves the list NotLoaded, so a later tick tries again.
    static_cast<void>(load_.load());
}

}  // namespace svc_shell
