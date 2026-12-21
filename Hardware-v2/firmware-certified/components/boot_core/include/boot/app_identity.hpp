// uses-cert: stamp-file GOLD B45E-7736-A9A1-5A84
/// @file
/// What the app needs to recognise the radio: its serial number and the
/// chips that have started.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>

#include "boot/boot_constants.hpp"

namespace boot {

/// The factory identifier of the EEPROM U1, first byte first.
using Eui64 = std::array<std::uint8_t, kEui64Bytes>;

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
// uses-cert: stamp GOLD AC6B-99E7-1A46-B019
struct AppIdentity {
    /// The identifier read from the EEPROM; empty when it was not read.
    std::optional<Eui64> eui64;
    /// The chips that have started.
    ChipStates chips;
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

/// The EUI-64 as upper-case hexadecimal, empty when it was not read or is
/// blank (every byte erased or zero), so that no serial is ever made up.
[[nodiscard]] std::string serialNumberText(const std::optional<Eui64> &eui64);

}  // namespace boot
