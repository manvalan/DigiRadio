// uses-cert: stamp-file GOLD B039-1471-4B93-46FA
/// @file
/// Copy of the Wi-Fi texts into the fixed fields of the driver settings.

#include "boot_shell/wifi_config_field.hpp"

#include <algorithm>
#include <cstddef>

namespace boot_shell {

// uses-cert: stamp GOLD 4BB4-787C-1AB0-D2EB
void fillWholeField(std::span<std::uint8_t> field,
                    std::string_view text) noexcept
{
    const std::size_t count = std::min(text.size(), field.size());
    std::ranges::copy(text.substr(0, count), field.begin());
    std::ranges::fill(field.subspan(count), 0);
}

// uses-cert: stamp GOLD A079-6DA5-251F-6022
void fillCredentialFields(std::span<std::uint8_t> ssidField,
                          std::span<std::uint8_t> passwordField,
                          std::string_view ssid,
                          std::string_view password) noexcept
{
    fillWholeField(ssidField, ssid);
    fillWholeField(passwordField, password);
}

}  // namespace boot_shell
