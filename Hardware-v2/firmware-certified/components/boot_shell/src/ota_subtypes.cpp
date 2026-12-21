// uses-cert: stamp-file GOLD EA81-BF67-DDA2-27A9
/// @file
/// Mapping between OTA slot indices and partition subtypes.

#include "boot_shell/ota_subtypes.hpp"

#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD BAA4-C4DA-DBA6-D222
std::uint8_t subtypeOfSlot(std::uint8_t index) noexcept
{
    return static_cast<std::uint8_t>(kFirstOtaSubtype + index);
}

// uses-cert: stamp GOLD 909A-1861-C99A-33A8
std::uint8_t slotOfSubtype(std::uint8_t subtype) noexcept
{
    return static_cast<std::uint8_t>(subtype - kFirstOtaSubtype);
}

}  // namespace boot_shell
