// uses-cert: stamp-file GOLD E112-6917-1261-7B1F
/// @file
/// Seam over the read of the ESP32 flash chip. It has no write and no erase.
#pragma once

#include <cstdint>
#include <span>

#include "boot_shell/esp_values.hpp"

namespace radio_shell {

/// Read access to the main flash chip by absolute address.
// uses-cert: stamp GOLD E197-AE38-F1FF-38AE
class IFlashChipApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IFlashChipApi() = default;

    /// Fills out with the bytes at the address; returns the ESP-IDF code.
    [[nodiscard]] virtual boot_shell::EspCode readChip(
        std::uint32_t address, std::span<std::uint8_t> out) const = 0;
};

}  // namespace radio_shell
