// uses-cert: stamp-file GOLD B912-AC3A-CB76-12BA
/// @file
/// The texts that identify the board and its image.

#include "boot/app_identity.hpp"

#include <algorithm>
#include <span>
#include <string_view>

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

/// Two hexadecimal digits for each byte, from the given alphabet.
// uses-cert: stamp GOLD 1C52-F15B-AE57-7343
std::string hexText(std::span<const std::uint8_t> bytes,
                    std::string_view digits)
{
    std::string text;
    for (const std::uint8_t byte : bytes) {
        text += digits[(byte >> kJsonNibbleBits) & kJsonNibbleMask];
        text += digits[byte & kJsonNibbleMask];
    }
    return text;
}

}  // namespace

// uses-cert: stamp GOLD F8F3-C579-3B8B-1022
std::string serialNumberText(const std::optional<Eui64> &eui64)
{
    if (!eui64.has_value() || isBlank(*eui64)) {
        return kSerialUnknown;
    }
    return hexText(std::span(*eui64).subspan<kSerialEuiOffset>(),
                   kSerialHexDigits);
}

// uses-cert: stamp GOLD C044-79D7-28D6-8CCB
std::string eui64Text(const std::optional<Eui64> &eui64)
{
    if (!eui64.has_value() || isBlank(*eui64)) {
        return {};
    }
    return hexText(*eui64, kSerialHexDigits);
}

// uses-cert: stamp GOLD CCB8-DF38-1216-6355
std::string firmwareText(const ImageIdentity &image)
{
    std::string text = image.version;
    if (image.elfSha.has_value()) {
        text += kFwShaSeparator;
        text += hexText(std::span(*image.elfSha).first<kFwShaDigits / 2>(),
                        kJsonHexDigits);
    }
    return text;
}

}  // namespace boot
