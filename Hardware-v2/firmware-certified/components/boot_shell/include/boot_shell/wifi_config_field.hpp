// uses-cert: stamp-file GOLD 7ED0-F43A-806D-35B6
/// @file
/// Copy of the Wi-Fi texts into the fixed fields of the driver settings.
#pragma once

#include <cstdint>
#include <span>
#include <string_view>

namespace boot_shell {

/// Copies the text into a field whose length the driver knows: a text as long
/// as the field fills it with no terminator, as an SSID of 32 bytes does. The
/// rest of the field is zeroed; a longer text is cut at the field.
void fillWholeField(std::span<std::uint8_t> field,
                    std::string_view text) noexcept;

/// Fills the network name and password fields of the driver settings. A
/// password shorter than its field ends with a terminator; a hex key of
/// kWifiPskHexDigits fills it whole. The texts are those of
/// boot::WifiCredentials, which already fit.
void fillCredentialFields(std::span<std::uint8_t> ssidField,
                          std::span<std::uint8_t> passwordField,
                          std::string_view ssid,
                          std::string_view password) noexcept;

}  // namespace boot_shell
