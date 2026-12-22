// uses-cert: stamp-file GOLD 2DAD-3503-7E18-808E
/// @file
/// ESP-IDF forwarder of the flash seam.

#include "radio_shell/idf_flash_chip_api.hpp"

#include "esp_flash.h"

namespace radio_shell {

// uses-cert: stamp GOLD 3B2E-29B8-01A8-A138
boot_shell::EspCode IdfFlashChipApi::readChip(
    std::uint32_t address, std::span<std::uint8_t> out) const
{
    return esp_flash_read(esp_flash_default_chip, out.data(), address,
                          static_cast<std::uint32_t>(out.size()));
}

}  // namespace radio_shell
