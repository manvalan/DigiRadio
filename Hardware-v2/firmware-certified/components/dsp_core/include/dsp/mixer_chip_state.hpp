// uses-cert: stamp-file GOLD C600-04A4-FBB7-357F
/// @file
/// The levels of the inputs and the output mute as the chip holds it. It
/// writes nothing.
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
// uses-cert: stamp GOLD 4E78-355D-8F1F-6068
struct MixerChipState {
    /// In the order of TrimInput.
    std::array<TrimGain, kMixerStripCount> trims;
    /// Mute of the Bluetooth output.
    MuteState outputMute;
};

/// The levels given to the inputs, which only the firmware knows, with both
/// cells of the output mute, which is Muted only with both closed. A bus
/// error is passed on.
[[nodiscard]] std::expected<MixerChipState, DspError> readMixerChipState(
    IAdauBus& bus, const std::array<TrimGain, kMixerStripCount>& levels);

}  // namespace dsp
