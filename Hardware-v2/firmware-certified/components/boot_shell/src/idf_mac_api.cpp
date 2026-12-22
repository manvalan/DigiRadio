// uses-cert: stamp-file GOLD 74FF-4B43-05B6-64AF
/// @file
/// ESP-IDF forwarder of the MAC seam.

#include "boot_shell/idf_mac_api.hpp"

#include <array>
#include <cstdint>

#include "boot_shell/esp_result.hpp"
#include "esp_mac.h"

namespace boot_shell {

// uses-cert: stamp GOLD 4873-5B3F-0ECB-E688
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
