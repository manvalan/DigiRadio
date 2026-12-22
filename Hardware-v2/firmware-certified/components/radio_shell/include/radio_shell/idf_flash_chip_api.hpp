// uses-cert: stamp-file GOLD 81DD-3CE3-3634-6987
/// @file
/// ESP-IDF implementation of the flash seam. Compiled for the target only.
#pragma once

#include <cstdint>
#include <span>

#include "radio_shell/flash_chip_api.hpp"

namespace radio_shell {

/// Forwards the read to the default flash chip of ESP-IDF.
// uses-cert: stamp GOLD 0D3A-14DE-40F5-5628
class IdfFlashChipApi final : public IFlashChipApi {
public:
    /// Fills out with the bytes of the main flash at the address.
    [[nodiscard]] boot_shell::EspCode readChip(
        core::FlashOffset address, std::span<std::uint8_t> out) const override;
};

}  // namespace radio_shell
