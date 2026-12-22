// uses-cert: stamp-file GOLD 0271-B94E-F969-A99B
/// @file
/// Health of the radio at one instant, as plain values.
#pragma once

#include <cstdint>
#include "core/quantity.hpp"
#include <optional>

#include "radio/crystal_resolver.hpp"
#include "radio/dab_signal.hpp"
#include "radio/fm_signal.hpp"
#include "radio/radio_error.hpp"
#include "radio/store_report.hpp"

namespace radio {

/// Band whose firmware the chip runs.
enum class RadioBand : std::uint8_t {
    /// No band has been chosen.
    None,
    /// FM.
    Fm,
    /// DAB.
    Dab,
};

/// What the chip was asked to do at its last boot, and how it went.
// uses-cert: stamp GOLD FC0F-D9D9-2D5F-0CBB
struct RadioBoot {
    /// Band of the last boot.
    RadioBand band = RadioBand::None;
    /// The chip runs its firmware.
    bool booted = false;
    /// How long the boot took, in milliseconds.
    core::Delay<core::ms> duration{0};
};

/// Health of the radio. With the analog side off only the store and the
/// crystal mean something: they are read from the ESP32 memories and the
/// EEPROM, while no one may touch the bus of the chip for the rest.
// uses-cert: stamp GOLD 6FBA-CFAB-D247-E4CC
struct RadioHealth {
    /// The analog side of the board is powered.
    bool analog = false;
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
