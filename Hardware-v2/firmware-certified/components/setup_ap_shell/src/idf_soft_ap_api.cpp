// uses-cert: stamp-file GOLD C834-97D7-B4A0-9809
/// @file
/// ESP-IDF calls of the access point.

#include "setup_ap_shell/idf_soft_ap_api.hpp"

#include <algorithm>
#include <cstdint>
#include <expected>
#include <iterator>
#include <string_view>

#include "boot/wifi_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/wifi_config_field.hpp"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "setup_ap/setup_ap_constants.hpp"
#include "setup_ap_shell/soft_ap_shell_constants.hpp"

namespace setup_ap_shell {

namespace {

/// Fills the driver settings of a WPA2 access point.
// uses-cert: stamp GOLD 6C19-B37C-C114-41E0
void fillSettings(wifi_ap_config_t& ap, const setup_ap::ApConfig& config)
{
    const std::string_view name = config.ssid.text();
    boot_shell::fillWholeField(ap.ssid, name);
    boot_shell::fillWholeField(ap.password,
                               config.passphrase.secret().view());
    ap.ssid_len = static_cast<std::uint8_t>(name.size());
    ap.channel = setup_ap::kApInitialChannel;
    ap.authmode = WIFI_AUTH_WPA2_PSK;
    ap.max_connection = setup_ap::kApMaxClients;
}

/// Zeroes the copy of the passphrase held in the settings.
// uses-cert: stamp GOLD A268-1050-4135-0BA6
void wipePassphrase(wifi_ap_config_t& ap)
{
    // Volatile writes: the optimizer may not drop them as dead stores.
    std::fill_n(static_cast<volatile std::uint8_t*>(ap.password),
                std::size(ap.password), std::uint8_t{0});
}

}  // namespace

// The access point needs lwIP and the default event loop. Today the Wi-Fi
// task, the only one that reaches it, starts with the stack up: any other way
// to it must stay behind boot::NetworkUpGate.
// uses-cert: stamp GOLD BADC-968D-17BD-D3B2
boot_shell::EspResult<void> IdfSoftApApi::createInterface()
{
    if (esp_netif_get_handle_from_ifkey(kAccessPointInterfaceKey) !=
        nullptr) {
        return {};
    }
    if (esp_netif_create_default_wifi_ap() == nullptr) {
        return std::unexpected(boot_shell::kEspFail);
    }
    return {};
}

// uses-cert: stamp GOLD 34B5-ECE2-EA7B-C5C7
boot_shell::EspResult<void> IdfSoftApApi::stopRadio()
{
    return boot_shell::statusOf(esp_wifi_stop());
}

/// Storage comes first: otherwise the mode and the settings go to flash.
// uses-cert: stamp GOLD 400B-64F7-302E-8975
boot_shell::EspResult<void> IdfSoftApApi::enterAccessPointAndStation()
{
    return boot_shell::statusOf(esp_wifi_set_storage(WIFI_STORAGE_RAM))
        .and_then([] {
            return boot_shell::statusOf(esp_wifi_set_mode(WIFI_MODE_APSTA));
        });
}

// uses-cert: stamp GOLD C97D-DEAC-32DB-B529
boot_shell::EspResult<void> IdfSoftApApi::configure(
    const setup_ap::ApConfig& config)
{
    wifi_config_t settings{};
    fillSettings(settings.ap, config);
    const esp_err_t code = esp_wifi_set_config(WIFI_IF_AP, &settings);
    wipePassphrase(settings.ap);
    return boot_shell::statusOf(code);
}

// uses-cert: stamp GOLD 127A-3BAC-3A02-8231
boot_shell::EspResult<void> IdfSoftApApi::startRadio()
{
    return boot_shell::statusOf(esp_wifi_start()).and_then([] {
        return boot_shell::statusOf(
            esp_wifi_set_max_tx_power(boot::kWifiTxPowerQuarterDbm));
    });
}

// uses-cert: stamp GOLD 27C3-8384-8DC7-86AA
boot_shell::EspResult<void> IdfSoftApApi::leaveAccessPoint()
{
    return boot_shell::statusOf(esp_wifi_set_mode(WIFI_MODE_STA));
}

}  // namespace setup_ap_shell
