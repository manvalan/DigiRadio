// uses-cert: stamp-file GOLD 589A-6A7F-E64D-673F
/// @file
/// The Wi-Fi station address read from the chip.
#include "composition/sta_mac.hpp"

#include "esp_mac.h"

namespace composition {

// uses-cert: stamp GOLD 11D0-8E1B-5F63-0EF9
std::optional<net_shell::MacAddress> IdfStaMac::read() const
{
    net_shell::MacAddress mac{};
    if (esp_read_mac(mac.data(), ESP_MAC_WIFI_STA) != ESP_OK) {
        return std::nullopt;
    }
    return mac;
}

}  // namespace composition
