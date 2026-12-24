// uses-cert: stamp-file GOLD DC1E-591B-4524-0711
/// @file
/// ESP-IDF implementation of the flash seam. Compiled for the target only.
#pragma once

#include <cstdint>
#include <span>

#include "radio_shell/flash_chip_api.hpp"

namespace radio_shell {

/// Forwards the read to the default flash chip of ESP-IDF.
// uses-cert: stamp GOLD 7FA2-2881-EE67-CD30
class IdfFlashChipApi final : public IFlashChipApi {
public:
    /// Fills out with the bytes of the main flash at the address.
    [[nodiscard]] boot_shell::EspCode readChip(
        core::FlashOffset address, std::span<std::uint8_t> out) const override;
};

}  // namespace radio_shell
