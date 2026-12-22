// uses-cert: stamp-file GOLD 09BF-4DA9-3F75-B98E
/// @file
/// Health of the radio at one instant, as plain values.
#pragma once

#include <cstdint>
#include <optional>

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
// uses-cert: stamp GOLD F43B-4B8E-E244-ADE3
struct RadioBoot {
    /// Band of the last boot.
    RadioBand band = RadioBand::None;
    /// The chip runs its firmware.
    bool booted = false;
    /// How long the boot took, in milliseconds.
    std::uint32_t durationMs = 0;
};

/// Health of the radio. With the analog side off only the store means
/// something: it is read from the ESP32 flash, while no one may touch the
/// bus to fill the other members.
// uses-cert: stamp GOLD CCD8-FC05-65F4-DEDC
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
};

}  // namespace radio
