// uses-cert: stamp-file GOLD 38AA-BB76-5ED4-49EC
/// @file
/// The radio in one letter, for the compact summary of the maintenance BLE.
#pragma once

#include "radio/radio_health.hpp"

namespace radio {

/// What the radio is doing. The value is the letter of the protocol.
enum class RadioBrief : char {
    /// The analog side is off.
    Off = 'o',
    /// The analog side is on and the chip runs no firmware.
    Idle = 'i',
    /// The chip is booting.
    Booting = 'b',
    /// The chip runs FM.
    Fm = 'f',
    /// The chip runs DAB.
    Dab = 'd',
    /// The last command failed.
    Error = 'e',
};

/// Gives the letter of the radio. A query like IRadioHealthSource: it never
/// uses the bus and is safe to call from another task than the owner's.
// uses-cert: stamp GOLD 3121-7B09-1421-8128
class IRadioBriefState {
public:
    /// Lets the concrete state release its resources.
    virtual ~IRadioBriefState() = default;

    /// The letter at the moment of the read.
    [[nodiscard]] virtual RadioBrief brief() const = 0;
};

/// The letter of a published health. Pure; it never answers Booting, which
/// no health shows.
[[nodiscard]] RadioBrief briefOf(const RadioHealth& health) noexcept;

}  // namespace radio
