// uses-cert: stamp-file GOLD 6DE0-8B20-512A-3622
/// @file
/// The station never takes away the access point of this boot.

#include "boot_shell/station_mode.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 0540-552F-94DF-6EEA
RadioMode stationModeFor(RadioMode current) noexcept
{
    const bool accessPointOn = current == RadioMode::AccessPoint ||
                               current == RadioMode::AccessPointAndStation;
    return accessPointOn ? RadioMode::AccessPointAndStation
                         : RadioMode::Station;
}

}  // namespace boot_shell
