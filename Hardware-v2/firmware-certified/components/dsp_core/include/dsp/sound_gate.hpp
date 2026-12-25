// uses-cert: stamp-file GOLD A06C-DDBC-E1CE-7137
/// @file
/// Which commands a held sound still takes.
#pragma once

#include <optional>

#include "dsp/audio_command.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/sound_hold.hpp"

namespace dsp {

/// Whether the command could open or raise the sound. Only Mute, muting the
/// Bluetooth output, ducking and a volume strictly below the current one do
/// not; every other command does, a new one included. With the current
/// volume unknown every volume does.
[[nodiscard]] bool opensSound(
    const AudioCommand& command, std::optional<double> currentDb);

/// What a command refused for that reason is answered.
[[nodiscard]] DspError heldError(HoldReason reason) noexcept;

}  // namespace dsp
