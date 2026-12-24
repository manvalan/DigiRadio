// uses-cert: stamp-file GOLD 4CA7-23A6-9E12-5D72
/// @file
/// Copy of the Wi-Fi texts into the fixed fields of the driver settings.

#include "boot_shell/wifi_config_field.hpp"

#include <algorithm>
#include <cstddef>

namespace boot_shell {

// uses-cert: stamp GOLD D88E-30B2-551C-8563
void fillWholeField(std::span<std::uint8_t> field,
                    std::string_view text) noexcept
{
    const std::size_t count = std::min(text.size(), field.size());
    std::ranges::copy(text.substr(0, count), field.begin());
    std::ranges::fill(field.subspan(count), 0);
}

// uses-cert: stamp GOLD FB95-F042-6CD8-07A7
void fillCredentialFields(std::span<std::uint8_t> ssidField,
                          std::span<std::uint8_t> passwordField,
                          std::string_view ssid,
                          std::string_view password) noexcept
{
    fillWholeField(ssidField, ssid);
    fillWholeField(passwordField, password);
}

}  // namespace boot_shell
