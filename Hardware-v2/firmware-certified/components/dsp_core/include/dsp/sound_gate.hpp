// uses-cert: stamp-file GOLD B43E-8BA3-1021-BAF6
/// @file
/// Which commands a held sound still takes.
#pragma once

#include <optional>

#include "dsp/audio_command.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/mixer_chip_state.hpp"
#include "dsp/sound_hold.hpp"

namespace dsp {

/// Whether the command could open or raise the sound. Only Mute, muting the
/// Bluetooth output, ducking, a volume strictly below the current one and an
/// input trim strictly below the one the input has do not; every other
/// command does, a new one included. With the current volume unknown every
/// volume does, and with the chip's trims unknown every trim.
[[nodiscard]] bool opensSound(const AudioCommand& command,
    std::optional<double> currentDb, const MixerChipState* chip = nullptr);

/// What a command refused for that reason is answered.
[[nodiscard]] DspError heldError(HoldReason reason) noexcept;

}  // namespace dsp
