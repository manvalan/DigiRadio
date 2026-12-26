// uses-cert: stamp-file GOLD 6DBC-BF5D-32E3-121F
/// @file
/// Wi-Fi and mDNS of the recovery image.

#include "network.hpp"

#include <algorithm>
#include <span>

#include "esp_event.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_wifi.h"
#include "mdns.h"
#include "recovery_constants.hpp"

namespace recovery_app {

namespace {

/// Creates the event loop and the two default interfaces.
// uses-cert: stamp GOLD 209B-6FB6-ECDD-49C7
BootResult createInterfaces()
{
    return stepOf(esp_netif_init(), BootError::NetworkStack)
        .and_then([] {
            return stepOf(esp_event_loop_create_default(),
                          BootError::NetworkStack);
        })
        .transform([] {
            esp_netif_create_default_wifi_sta();
            esp_netif_create_default_wifi_ap();
        });
}

/// Initialises the driver without its NVS storage.
// uses-cert: stamp GOLD 7E63-D0AD-E943-175F
BootResult initDriver()
{
    wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
    config.nvs_enable = 0;
    return stepOf(esp_wifi_init(&config), BootError::Radio);
}

/// Fills a passphrase that nobody is told: R.00 has no board secret yet and
/// an access point is never left open.
// uses-cert: stamp GOLD 2789-4879-920E-CBCC
void drawPassphrase(std::span<std::uint8_t> passphrase)
{
    esp_fill_random(passphrase.data(), passphrase.size());
    for (std::uint8_t& letter : passphrase) {
        letter = kApAlphabet[letter % (sizeof(kApAlphabet) - 1)];
    }
}

/// The closed access point of the tracer bullet.
// uses-cert: stamp GOLD 7F19-345A-D387-A3CB
wifi_config_t accessPointConfig()
{
    wifi_config_t config{};
    std::ranges::copy(kApName, config.ap.ssid);
    drawPassphrase(std::span(config.ap.password).first(kApPassphraseChars));
    config.ap.channel = kApChannel;
    config.ap.max_connection = kApStations;
    config.ap.authmode = WIFI_AUTH_WPA2_PSK;
    return config;
}

/// Sets station plus access point and starts the radio.
// uses-cert: stamp GOLD 88BF-4E32-1216-039C
BootResult startRadio()
{
    wifi_config_t accessPoint = accessPointConfig();
    return stepOf(esp_wifi_set_mode(WIFI_MODE_APSTA), BootError::Radio)
        .and_then([&accessPoint] {
            return stepOf(esp_wifi_set_config(WIFI_IF_AP, &accessPoint),
                          BootError::Radio);
        })
        .and_then([] { return stepOf(esp_wifi_start(), BootError::Radio); });
}

}  // namespace

// uses-cert: stamp GOLD C5FC-9143-B38A-962C
BootResult startNetwork()
{
    return createInterfaces().and_then(initDriver).and_then(startRadio);
}

// uses-cert: stamp GOLD 8399-C5E8-3B0A-5C78
BootResult announceName()
{
    return stepOf(mdns_init(), BootError::Name).and_then([] {
        return stepOf(mdns_hostname_set(kHostName), BootError::Name);
    });
}

}  // namespace recovery_app
