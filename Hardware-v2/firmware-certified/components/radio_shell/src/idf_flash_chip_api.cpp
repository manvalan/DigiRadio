// uses-cert: stamp-file GOLD 6BAD-725C-8A55-B4AC
/// @file
/// ESP-IDF forwarder of the flash seam.

#include "radio_shell/idf_flash_chip_api.hpp"

#include "esp_flash.h"

namespace radio_shell {

// uses-cert: stamp GOLD 6391-C241-B004-6D3E
boot_shell::EspCode IdfFlashChipApi::readChip(
    core::FlashOffset address, std::span<std::uint8_t> out) const
{
    return esp_flash_read(esp_flash_default_chip, out.data(),
                          static_cast<std::uint32_t>(
                              address.fromOrigin().value()),
                          static_cast<std::uint32_t>(out.size()));
}

}  // namespace radio_shell
