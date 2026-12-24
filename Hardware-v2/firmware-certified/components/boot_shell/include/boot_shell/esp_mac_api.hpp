// uses-cert: stamp-file GOLD 5B84-E6C4-3CCF-2142
/// @file
/// Seam over the ESP-IDF read of the factory MAC addresses.
#pragma once

#include "boot_shell/esp_values.hpp"
#include "core/ids.hpp"

namespace boot_shell {

/// The MAC address the radio's own access point uses.
// uses-cert: stamp GOLD E39A-B2C2-D1C0-55D6
class IEspMacApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspMacApi() = default;

    /// The softAP MAC address, read from the chip.
    [[nodiscard]] virtual EspResult<core::MacAddress> softApMac() const = 0;
};

}  // namespace boot_shell
