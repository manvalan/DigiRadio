// uses-cert: stamp-file GOLD A85B-A493-8302-910C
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
// uses-cert: stamp GOLD A20A-D5F3-1FFC-0922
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
    // uses-cert: stamp GOLD F0A2-23CA-E78B-EB21
    [[nodiscard]] bool isTuned() const noexcept
    {
        return fm.has_value() || dab.has_value();
    }
};

}  // namespace radio
