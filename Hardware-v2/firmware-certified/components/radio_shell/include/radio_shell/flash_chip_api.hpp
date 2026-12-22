// uses-cert: stamp-file GOLD 97DC-F0FF-9452-9475
/// @file
/// Seam over the read of the ESP32 flash chip. It has no write and no erase.
#pragma once

#include <cstdint>
#include <span>

#include "core/point.hpp"

#include "boot_shell/esp_values.hpp"

namespace radio_shell {

/// Read access to the main flash chip by absolute address.
// uses-cert: stamp GOLD 46A2-2BB1-D4E6-B7A3
class IFlashChipApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IFlashChipApi() = default;

    /// Fills out with the bytes at the address; returns the ESP-IDF code.
    [[nodiscard]] virtual boot_shell::EspCode readChip(
        core::FlashOffset address, std::span<std::uint8_t> out) const = 0;
};

}  // namespace radio_shell
