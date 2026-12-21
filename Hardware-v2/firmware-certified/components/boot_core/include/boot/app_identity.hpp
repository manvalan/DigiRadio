// uses-cert: stamp-file GOLD 7024-E478-27C0-8170
/// @file
/// What the app needs to recognise the radio: its identifier, the running
/// image and the chips that have started.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>

#include "boot/boot_constants.hpp"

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

/// What is known of the list of stations saved on the board.
enum class StoredListState {
    /// Nothing has reported it.
    Unknown,
    /// Not read yet, or the read failed.
    NotLoaded,
    /// The saved list has been read.
    Loaded,
    /// The saved bytes cannot be read; only a reset brings the list back.
    Unreadable
};

/// The identity of the board at one instant.
// uses-cert: stamp GOLD CB54-BE58-FE1E-26CB
struct AppIdentity {
    /// The identifier read from the EEPROM; empty when it was not read.
    std::optional<Eui64> eui64;
    /// The chips that have started.
    ChipStates chips;
    /// The running image.
    ImageIdentity image{};
    /// The saved station list.
    StoredListState stations = StoredListState::Unknown;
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

/// The serial number of the legacy firmware: the six bytes of the EUI-64
/// read at address 0xFA, as 12 upper-case hexadecimal digits. A blank
/// memory is shown as it was read; "unknown" when it was not read.
[[nodiscard]] std::string serialNumberText(const std::optional<Eui64> &eui64);

/// The whole EUI-64 as 16 upper-case hexadecimal digits, empty when it was
/// not read or is blank (every byte erased or zero).
[[nodiscard]] std::string eui64Text(const std::optional<Eui64> &eui64);

/// The fw member of the running image, see kFwShaSeparator.
[[nodiscard]] std::string firmwareText(const ImageIdentity &image);

}  // namespace boot
