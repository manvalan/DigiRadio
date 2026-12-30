// uses-cert: stamp-file GOLD E4E3-FAED-6863-1A9E
/// @file
/// Translations of the sleep of the Wi-Fi station to and from ESP-IDF.

#include "boot_shell/idf_power_save.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 88DC-2D53-5B16-B5E0
wifi_ps_type_t driverPowerSave(boot::StationPowerSave mode) noexcept
{
    switch (mode) {
    case boot::StationPowerSave::None:
        return WIFI_PS_NONE;
    case boot::StationPowerSave::MaxModem:
        return WIFI_PS_MAX_MODEM;
    case boot::StationPowerSave::MinModem:
        break;
    }
    return WIFI_PS_MIN_MODEM;
}

// uses-cert: stamp GOLD 22BD-A98E-A211-7DE7
boot::StationPowerSave stationPowerSave(wifi_ps_type_t type) noexcept
{
    switch (type) {
    case WIFI_PS_NONE:
        return boot::StationPowerSave::None;
    case WIFI_PS_MAX_MODEM:
        return boot::StationPowerSave::MaxModem;
    default:
        return boot::StationPowerSave::MinModem;
    }
}

}  // namespace boot_shell
