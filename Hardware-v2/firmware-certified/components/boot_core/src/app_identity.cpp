// uses-cert: stamp-file GOLD 383F-7FB5-0322-6321
/// @file
/// The serial number of the board, from its EUI-64.

#include "boot/app_identity.hpp"

#include <algorithm>

#include "boot/json_constants.hpp"

namespace boot {

namespace {

/// True when every byte of the identifier has the given value.
// uses-cert: stamp GOLD 70DD-3D53-88B4-92DD
bool isFilledWith(const Eui64 &eui64, std::uint8_t value)
{
    return std::ranges::all_of(
        eui64, [value](std::uint8_t byte) { return byte == value; });
}

/// True for the content of an erased or silent memory.
// uses-cert: stamp GOLD 5399-1DD1-1E96-4D04
bool isBlank(const Eui64 &eui64)
{
    return isFilledWith(eui64, 0) || isFilledWith(eui64, kErasedByte);
}

}  // namespace

// uses-cert: stamp GOLD 4DBE-B7A6-E8CF-7DE1
std::string serialNumberText(const std::optional<Eui64> &eui64)
{
    if (!eui64.has_value() || isBlank(*eui64)) {
        return {};
    }
    std::string text;
    for (const std::uint8_t byte : *eui64) {
        text += kSerialHexDigits[(byte >> kJsonNibbleBits) & kJsonNibbleMask];
        text += kSerialHexDigits[byte & kJsonNibbleMask];
    }
    return text;
}

}  // namespace boot
