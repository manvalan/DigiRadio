// uses-cert: stamp-file GOLD D5E1-03BF-35FA-65CA
/// @file
/// Seam over the ESP-IDF read of the factory MAC addresses.
#pragma once

#include "boot_shell/esp_values.hpp"
#include "core/ids.hpp"

namespace boot_shell {

/// The MAC address the radio's own access point uses.
// uses-cert: stamp GOLD 1B45-E9EF-3747-B529
class IEspMacApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspMacApi() = default;

    /// The softAP MAC address, read from the chip.
    [[nodiscard]] virtual EspResult<core::MacAddress> softApMac() const = 0;
};

}  // namespace boot_shell
