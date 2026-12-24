// uses-cert: stamp-file GOLD D78B-57C7-4D3A-CE01
/// @file
/// What the app needs to recognise the radio: its identifier, the running
/// image and the chips that have started.
#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>

#include "boot/boot_constants.hpp"
#include "core/ids.hpp"

namespace boot {

/// The factory identifier of the EEPROM U1 as read from address 0xF8,
/// first byte first.
using Eui64 = std::array<std::uint8_t, kEui64Bytes>;

/// The SHA-256 of the ELF file, as in the app descriptor.
using ElfSha256 = std::array<std::uint8_t, kElfSha256Bytes>;

/// The running image, as its ESP-IDF app descriptor describes it.
// uses-cert: stamp GOLD 16D9-47CF-1B29-2D1D
struct ImageIdentity {
    /// The version, from git describe; empty when it was not read.
    std::string version;
    /// The SHA-256 of the ELF file; empty when it was not read.
    std::optional<ElfSha256> elfSha;
};

/// What is known about the boot of a chip.
enum class ChipState {
    /// No service has declared a verified boot.
    NotVerified,
    /// The service of the chip has verified its boot.
    Verified
};

/// The boot state of each companion chip.
// uses-cert: stamp GOLD FDB8-9488-0480-FDA2
struct ChipStates {
    /// The radio receiver.
    ChipState si4684 = ChipState::NotVerified;
    /// The audio processor.
    ChipState adau1452 = ChipState::NotVerified;
    /// The Bluetooth module.
    ChipState bt1058 = ChipState::NotVerified;
};

/// The identity of the board at one instant.
// uses-cert: stamp GOLD A4F5-BE28-FC04-319A
struct AppIdentity {
    /// The identifier read from the EEPROM; empty when it was not read.
    std::optional<Eui64> eui64;
    /// The chips that have started.
    ChipStates chips;
    /// The running image.
    ImageIdentity image{};
};

/// Read-only source of the identity. A read changes nothing and returns at
/// once, with values already read from the hardware: it does no bus access
/// that can hold the HTTP server.
// uses-cert: stamp GOLD 558C-32AF-26D1-92C1
class IAppIdentitySource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IAppIdentitySource() = default;

    /// The identity at the moment of the read.
    [[nodiscard]] virtual AppIdentity identity() const = 0;
};

/// Why an identifier gives no serial number.
enum class SerialError : std::uint8_t {
    /// Every byte is 0x00 or every byte is 0xFF: nothing was read.
    Blank
};

/// The serial number of the legacy firmware: the six bytes of the EUI-64
/// read at address 0xFA. It is never made up from a blank identifier.
// uses-cert: stamp GOLD 6A17-3329-9B7B-F60B
class SerialNumber {
public:
    /// The serial number of the identifier, unless the identifier is blank.
    [[nodiscard]] static std::expected<SerialNumber, SerialError> make(
        const core::Eui64 &eui64) noexcept;

    /// The serial number as 12 upper-case hexadecimal digits.
    [[nodiscard]] std::string text() const;

private:
    /// Keeps the bytes of a serial number already checked by make().
    // uses-cert: stamp GOLD 211A-4078-22DE-D977
    explicit SerialNumber(
        const std::array<std::uint8_t, kEui48Bytes> &eui48) noexcept
        : eui48_(eui48)
    {
    }

    std::array<std::uint8_t, kEui48Bytes> eui48_;
};

/// The text of the SerialNumber of the identifier; "unknown" when the
/// identifier was not read or is blank.
[[nodiscard]] std::string serialNumberText(const std::optional<Eui64> &eui64);

/// The whole EUI-64 as 16 upper-case hexadecimal digits, empty when it was
/// not read or is blank (every byte erased or zero).
[[nodiscard]] std::string eui64Text(const std::optional<Eui64> &eui64);

/// The fw member of the running image, see kFwShaSeparator.
[[nodiscard]] std::string firmwareText(const ImageIdentity &image);

}  // namespace boot
