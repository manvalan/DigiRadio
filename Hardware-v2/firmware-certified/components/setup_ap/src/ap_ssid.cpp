// uses-cert: stamp-file GOLD 745F-27EB-852D-425F
/// @file
/// Name of the access point from the board address.

#include "setup_ap/ap_ssid.hpp"

#include <algorithm>
#include <span>

#include "boot/boot_constants.hpp"

namespace setup_ap {

namespace {

/// Writes the two hexadecimal digits of a byte and returns what follows.
// uses-cert: stamp GOLD 32AF-367A-8B4D-15C6
char* writeHex(std::uint8_t byte, char* out) noexcept
{
    *out++ = boot::kSerialHexDigits[byte >> kDigitBits];
    *out++ = boot::kSerialHexDigits[byte & kLowDigitMask];
    return out;
}

}  // namespace

// uses-cert: stamp GOLD 7175-FA02-22ED-78FF
ApSsid ApSsid::forBoard(const core::MacAddress& mac) noexcept
{
    ApSsid ssid;
    const std::string_view prefix{kApSsidPrefix};
    char* out = std::ranges::copy(prefix, ssid.text_.begin()).out;
    for (const std::uint8_t byte : mac.bytes().last<kApSsidMacBytes>()) {
        out = writeHex(byte, out);
    }
    return ssid;
}

// uses-cert: stamp GOLD E33A-84D8-8066-AA96
std::string_view ApSsid::text() const noexcept
{
    return {text_.data(), text_.size()};
}

}  // namespace setup_ap
