// uses-cert: stamp-file GOLD 8F75-2220-A190-589A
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
// uses-cert: stamp GOLD 702E-5DAD-134A-6ABF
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
// uses-cert: stamp GOLD 7925-7AD2-89BB-E715
struct ChipStates {
    /// The radio receiver.
    ChipState si4684 = ChipState::NotVerified;
    /// The audio processor.
    ChipState adau1452 = ChipState::NotVerified;
    /// The Bluetooth module.
    ChipState bt1058 = ChipState::NotVerified;
};

/// The identity of the board at one instant.
// uses-cert: stamp GOLD 3134-BBA5-DB90-3814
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
// uses-cert: stamp GOLD 3A4B-6E4D-2E0F-E7A1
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
// uses-cert: stamp GOLD 8284-A317-3E78-75CA
class SerialNumber {
public:
    /// The serial number of the identifier, unless the identifier is blank.
    [[nodiscard]] static std::expected<SerialNumber, SerialError> make(
        const core::Eui64 &eui64) noexcept;

    /// The serial number as 12 upper-case hexadecimal digits.
    [[nodiscard]] std::string text() const;

private:
    /// Keeps the bytes of a serial number already checked by make().
    // uses-cert: stamp GOLD 97DC-0B48-4726-CD63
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
