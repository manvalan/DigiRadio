// uses-cert: stamp-file GOLD 62FA-C58C-6676-31D5
/// @file
/// Which radio mode the station start asks for, given the mode the driver
/// already holds. Pure, so the choice tests on the build machine.
#pragma once

#include <cstdint>

namespace boot_shell {

/// Roles the Wi-Fi radio holds.
enum class RadioMode : std::uint8_t {
    /// No role, or a driver that is not up yet.
    None,
    /// Station only.
    Station,
    /// Access point only.
    AccessPoint,
    /// Access point and station together.
    AccessPointAndStation
};

/// Mode that starts the station and keeps an access point that is on.
[[nodiscard]] RadioMode stationModeFor(RadioMode current) noexcept;

}  // namespace boot_shell
