// uses-cert: stamp-file GOLD 888E-7454-9A04-61C5
/// @file
/// The Wi-Fi station address read from the chip.
#include "composition/sta_mac.hpp"

#include "esp_mac.h"

namespace composition {

// uses-cert: stamp GOLD 9168-4CB8-82FF-33E7
std::optional<net_shell::MacAddress> IdfStaMac::read() const
{
    net_shell::MacAddress mac{};
    if (esp_read_mac(mac.data(), ESP_MAC_WIFI_STA) != ESP_OK) {
        return std::nullopt;
    }
    return mac;
}

}  // namespace composition
