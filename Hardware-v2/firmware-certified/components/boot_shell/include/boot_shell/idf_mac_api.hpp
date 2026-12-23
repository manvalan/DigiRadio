// uses-cert: stamp-file GOLD 7887-6252-990A-E697
/// @file
/// ESP-IDF implementation of the MAC seam. Compiled for the target only.
#pragma once

#include "boot_shell/esp_mac_api.hpp"

namespace boot_shell {

/// Forwards to esp_read_mac.
// uses-cert: stamp GOLD B589-777B-A3F6-E0AF
class IdfMacApi final : public IEspMacApi {
public:
    /// The softAP MAC address.
    [[nodiscard]] EspResult<core::MacAddress> softApMac() const override;
};

}  // namespace boot_shell
