// uses-cert: stamp-file GOLD E490-C077-E3EA-7008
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
// uses-cert: stamp GOLD C1D4-CDD3-3146-AC7A
struct Listening {
    /// Band that runs, None when the chip does not.
    RadioBand band = RadioBand::None;
    /// Tuned FM frequency.
    std::optional<FmFrequency> fm{};
    /// Tuned DAB channel.
    std::optional<DabChannel> dab{};
    /// DAB service that plays.
    std::optional<DabServiceRef> service{};

    /// Whether a channel is tuned.
    // uses-cert: stamp GOLD F0A2-23CA-E78B-EB21
    [[nodiscard]] bool isTuned() const noexcept
    {
        return fm.has_value() || dab.has_value();
    }
};

}  // namespace radio
