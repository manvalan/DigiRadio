// uses-cert: stamp-file GOLD 03C7-85FC-1035-59CC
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

/// Copies the text into a field that always ends with a terminator, as the
/// passphrase does. The rest of the field is zeroed.
void fillTerminatedField(std::span<std::uint8_t> field,
                         std::string_view text) noexcept;

}  // namespace boot_shell
