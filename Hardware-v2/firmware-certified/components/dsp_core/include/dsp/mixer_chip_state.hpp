// uses-cert: stamp-file GOLD 816E-2E2D-47E2-B851
/// @file
/// The input trims and the output mute as the chip holds them. It writes
/// nothing.
#pragma once

#include <array>
#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/mixer_constants.hpp"
#include "dsp/sound_modes.hpp"
#include "dsp/sound_values.hpp"

namespace dsp {

/// What the chip holds of the mixer and no other status tells.
// uses-cert: stamp GOLD D795-5286-9FFA-2A10
struct MixerChipState {
    /// In the order of TrimInput.
    std::array<TrimGain, kMixerStripCount> trims;
    /// Mute of the Bluetooth output.
    MuteState outputMute;
};

/// Reads the left cell of each trim and both cells of the output mute, which
/// is Muted only with both closed. A trim outside its range is shown as the
/// nearer end. A bus error is passed on.
[[nodiscard]] std::expected<MixerChipState, DspError> readMixerChipState(
    IAdauBus& bus);

}  // namespace dsp
