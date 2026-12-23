// uses-cert: stamp-file GOLD 0627-0E08-A14B-01EE
/// @file
/// Name of the access point from the board address.

#include "setup_ap/ap_ssid.hpp"

#include <algorithm>
#include <span>

#include "boot/boot_constants.hpp"

namespace setup_ap {

namespace {

/// Writes the two hexadecimal digits of a byte and returns what follows.
// uses-cert: stamp GOLD 9FA2-5EDB-1426-3557
char* writeHex(std::uint8_t byte, char* out) noexcept
{
    *out++ = boot::kSerialHexDigits[byte >> kDigitBits];
    *out++ = boot::kSerialHexDigits[byte & kLowDigitMask];
    return out;
}

}  // namespace

// uses-cert: stamp GOLD B799-854F-6FAE-7E75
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

// uses-cert: stamp GOLD 51B7-7699-F2EB-50F2
std::string_view ApSsid::text() const noexcept
{
    return {text_.data(), text_.size()};
}

}  // namespace setup_ap
