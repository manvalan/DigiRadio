// uses-cert: stamp-file GOLD FDFE-6A68-3550-B8D9
/// @file
/// What the radio plays, to give it back after a calibration.
#pragma once

#include <optional>

#include "radio/dab_channel.hpp"
#include "radio/dab_command.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/radio_health.hpp"

namespace radio {

/// A photograph of the tuner.
// uses-cert: stamp GOLD DFAC-DCF6-4C64-707C
struct Listening {
    /// Band that runs, None when the chip does not.
    std::optional<Band> band{};
    /// Tuned FM frequency.
    std::optional<FmFrequency> fm{};
    /// Tuned DAB channel.
    std::optional<DabChannel> dab{};
    /// DAB service that plays.
    std::optional<DabServiceRef> service{};

    /// Whether a channel is tuned.
    // uses-cert: stamp GOLD 4B5B-A70A-6ECE-2198
    [[nodiscard]] bool isTuned() const noexcept
    {
        return fm.has_value() || dab.has_value();
    }
};

}  // namespace radio
