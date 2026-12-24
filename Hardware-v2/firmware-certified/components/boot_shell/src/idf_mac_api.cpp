// uses-cert: stamp-file GOLD 85AA-60BA-D7E4-B121
/// @file
/// ESP-IDF forwarder of the MAC seam.

#include "boot_shell/idf_mac_api.hpp"

#include <array>
#include <cstdint>

#include "boot_shell/esp_result.hpp"
#include "esp_mac.h"

namespace boot_shell {

// uses-cert: stamp GOLD 516C-C4D7-A9C4-F23B
EspResult<core::MacAddress> IdfMacApi::softApMac() const
{
    std::array<std::uint8_t, core::MacAddressTag::kLength> raw{};
    const auto read = statusOf(esp_read_mac(raw.data(), ESP_MAC_WIFI_SOFTAP));
    if (!read) {
        return std::unexpected(read.error());
    }
    return core::MacAddress{raw};
}

}  // namespace boot_shell
