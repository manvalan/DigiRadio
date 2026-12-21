// uses-cert: stamp-file GOLD D8AB-5307-5AB4-B032
/// @file
/// ESP-IDF implementation of the flash seam. Compiled for the target only.
#pragma once

#include <cstdint>
#include <span>

#include "radio_shell/flash_chip_api.hpp"

namespace radio_shell {

/// Forwards the read to the default flash chip of ESP-IDF.
// uses-cert: stamp GOLD 3C3F-B3F0-851E-BC74
class IdfFlashChipApi final : public IFlashChipApi {
public:
    /// Fills out with the bytes of the main flash at the address.
    [[nodiscard]] boot_shell::EspCode readChip(
        std::uint32_t address, std::span<std::uint8_t> out) const override;
};

}  // namespace radio_shell
