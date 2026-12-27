// uses-cert: stamp-file GOLD 8522-9F0C-30E5-E6C0
/// @file
/// The power saving of the Wi-Fi modem through ESP-IDF.

#include "boot_shell/idf_modem_power.hpp"

#include <expected>

#include "boot_shell/esp_constants.hpp"
#include "esp_wifi.h"

namespace boot_shell {

namespace {

/// The ESP-IDF value of a saving.
// uses-cert: stamp GOLD 7F4B-F8A3-DC17-05EA
[[nodiscard]] wifi_ps_type_t idfOf(boot::ModemSaving saving) noexcept
{
    switch (saving) {
    case boot::ModemSaving::Minimum:
        return WIFI_PS_MIN_MODEM;
    case boot::ModemSaving::Maximum:
        return WIFI_PS_MAX_MODEM;
    case boot::ModemSaving::None:
        break;
    }
    return WIFI_PS_NONE;
}

/// The saving of an ESP-IDF value.
// uses-cert: stamp GOLD 977B-EFF2-0597-BEE7
[[nodiscard]] boot::ModemSaving savingOf(wifi_ps_type_t type) noexcept
{
    switch (type) {
    case WIFI_PS_MIN_MODEM:
        return boot::ModemSaving::Minimum;
    case WIFI_PS_MAX_MODEM:
        return boot::ModemSaving::Maximum;
    default:
        break;
    }
    return boot::ModemSaving::None;
}

}  // namespace

std::expected<boot::ModemSaving, boot::BootError>
// uses-cert: stamp GOLD 2C3B-3836-9B8E-6916
IdfModemPower::saving() const
{
    wifi_ps_type_t type = WIFI_PS_NONE;
    if (esp_wifi_get_ps(&type) != kEspOk) {
        return std::unexpected(boot::BootError::ModemSavingFailed);
    }
    return savingOf(type);
}

// uses-cert: stamp GOLD C0B9-C57E-4A60-AEE6
std::expected<void, boot::BootError> IdfModemPower::setSaving(
    boot::ModemSaving saving)
{
    if (esp_wifi_set_ps(idfOf(saving)) != kEspOk) {
        return std::unexpected(boot::BootError::ModemSavingFailed);
    }
    return {};
}

}  // namespace boot_shell
