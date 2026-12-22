// uses-cert: stamp-file GOLD AA96-91C3-6CFF-64C3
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
// uses-cert: stamp GOLD 3A33-1995-672C-A8BF
bool isFilledWith(std::span<const std::uint8_t> eui64, std::uint8_t value)
{
    return std::ranges::all_of(
        eui64, [value](std::uint8_t byte) { return byte == value; });
}

/// True for the content of an erased or silent memory.
// uses-cert: stamp GOLD 030D-5129-6697-21DC
bool isBlank(std::span<const std::uint8_t> eui64)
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

// uses-cert: stamp GOLD DE63-A9B6-F669-1422
std::expected<SerialNumber, SerialError> SerialNumber::make(
    const core::Eui64 &eui64) noexcept
{
    if (isBlank(eui64.bytes())) {
        return std::unexpected(SerialError::Blank);
    }
    std::array<std::uint8_t, kEui48Bytes> eui48{};
    std::ranges::copy(eui64.bytes().subspan<kSerialEuiOffset>(),
                      eui48.begin());
    return SerialNumber(eui48);
}

// uses-cert: stamp GOLD 4D83-76FA-C89F-EAE5
std::string SerialNumber::text() const
{
    return hexText(eui48_, kSerialHexDigits);
}

// uses-cert: stamp GOLD 6F74-E392-AAAD-FBB5
std::string serialNumberText(const std::optional<Eui64> &eui64)
{
    if (!eui64.has_value()) {
        return kSerialUnknown;
    }
    return SerialNumber::make(core::Eui64(*eui64))
        .transform([](const SerialNumber &serial) { return serial.text(); })
        .value_or(kSerialUnknown);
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
