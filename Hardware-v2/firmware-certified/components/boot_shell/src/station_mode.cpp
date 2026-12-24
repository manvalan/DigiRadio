// uses-cert: stamp-file GOLD 398A-7713-47D1-1573
/// @file
/// The station never takes away the access point of this boot.

#include "boot_shell/station_mode.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 849A-E302-B0E8-C623
RadioMode stationModeFor(RadioMode current) noexcept
{
    const bool accessPointOn = current == RadioMode::AccessPoint ||
                               current == RadioMode::AccessPointAndStation;
    return accessPointOn ? RadioMode::AccessPointAndStation
                         : RadioMode::Station;
}

}  // namespace boot_shell
