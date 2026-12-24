// uses-cert: stamp-file GOLD 674F-77E1-F668-B188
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
// uses-cert: stamp GOLD 97D4-71BD-4782-AE86
bool isFilledWith(std::span<const std::uint8_t> eui64, std::uint8_t value)
{
    return std::ranges::all_of(
        eui64, [value](std::uint8_t byte) { return byte == value; });
}

/// True for the content of an erased or silent memory.
// uses-cert: stamp GOLD ED26-15D7-D5AE-23FD
bool isBlank(std::span<const std::uint8_t> eui64)
{
    return isFilledWith(eui64, 0) || isFilledWith(eui64, kErasedByte);
}

/// Two hexadecimal digits for each byte, from the given alphabet.
// uses-cert: stamp GOLD 37AB-7BA5-5142-7DD5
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

// uses-cert: stamp GOLD CB8D-C7DC-23FB-38A3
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

// uses-cert: stamp GOLD 5B3C-6270-B285-16DA
std::string SerialNumber::text() const
{
    return hexText(eui48_, kSerialHexDigits);
}

// uses-cert: stamp GOLD B3B2-503F-39F5-81AF
std::string serialNumberText(const std::optional<Eui64> &eui64)
{
    if (!eui64.has_value()) {
        return kSerialUnknown;
    }
    return SerialNumber::make(core::Eui64(*eui64))
        .transform([](const SerialNumber &serial) { return serial.text(); })
        .value_or(kSerialUnknown);
}

// uses-cert: stamp GOLD C837-331E-0F70-F2BA
std::string eui64Text(const std::optional<Eui64> &eui64)
{
    if (!eui64.has_value() || isBlank(*eui64)) {
        return {};
    }
    return hexText(*eui64, kSerialHexDigits);
}

// uses-cert: stamp GOLD 912E-FC00-B559-8CC2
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
