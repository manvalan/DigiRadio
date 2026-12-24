// uses-cert: stamp-file GOLD 23B5-1B0C-7070-9236
/// @file
/// ESP-IDF implementation of the MAC seam. Compiled for the target only.
#pragma once

#include "boot_shell/esp_mac_api.hpp"

namespace boot_shell {

/// Forwards to esp_read_mac.
// uses-cert: stamp GOLD 6B6A-4B51-37E6-0312
class IdfMacApi final : public IEspMacApi {
public:
    /// The softAP MAC address.
    [[nodiscard]] EspResult<core::MacAddress> softApMac() const override;
};

}  // namespace boot_shell
