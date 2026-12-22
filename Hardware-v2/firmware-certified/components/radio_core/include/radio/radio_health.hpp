// uses-cert: stamp-file GOLD E13A-19EA-7538-E1CA
/// @file
/// Health of the radio at one instant, as plain values.
#pragma once

#include <cstdint>
#include "core/quantity.hpp"
#include <optional>

#include "radio/band.hpp"
#include "radio/crystal_resolver.hpp"
#include "radio/dab_signal.hpp"
#include "radio/fm_signal.hpp"
#include "radio/radio_error.hpp"
#include "radio/store_report.hpp"

namespace radio {

/// Whether the analog side of the board is powered.
enum class AnalogSupply : std::uint8_t {
    /// Not powered.
    Off,
    /// Powered.
    On,
};

/// Whether the chip runs its firmware.
enum class ChipRun : std::uint8_t {
    /// It does not.
    NotBooted,
    /// It does.
    Booted,
};

/// What the chip was asked to do at its last boot, and how it went.
// uses-cert: stamp GOLD A3C3-5B9E-8A7A-6EBB
struct RadioBoot {
    /// Band of the last boot, empty when none was chosen.
    std::optional<Band> band{};
    /// Whether the chip runs its firmware.
    ChipRun run = ChipRun::NotBooted;
    /// How long the boot took, in milliseconds.
    core::Delay<core::ms> duration{0};
};

/// Health of the radio. With the analog side off only the store and the
/// crystal mean something: they are read from the ESP32 memories and the
/// EEPROM, while no one may touch the bus of the chip for the rest.
// uses-cert: stamp GOLD 872F-EDD6-4CF7-4907
struct RadioHealth {
    /// Power of the analog side.
    AnalogSupply analog = AnalogSupply::Off;
    /// Band and boot of the chip.
    RadioBoot chip{};
    /// The last failure, empty when nothing is wrong.
    std::optional<RadioError> lastError{};
    /// Last FM measure, when one was taken.
    std::optional<FmSignal> fm{};
    /// Last DAB measure, when one was taken.
    std::optional<DabSignal> dab{};
    /// State of the image store, when it was inspected.
    std::optional<StoreReport> store{};
    /// The crystal values in use and their records; known with the analog
    /// side off too.
    std::optional<ResolvedCrystal> crystal{};
};

}  // namespace radio
