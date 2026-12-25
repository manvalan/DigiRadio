// uses-cert: stamp-file GOLD 8309-3E4A-C48D-A0A1
/// @file
/// Which commands a held sound still takes.
#pragma once

#include <optional>

#include "dsp/audio_command.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/mixer_chip_state.hpp"
#include "dsp/sound_hold.hpp"

namespace dsp {

/// Whether the command could open or raise the sound. Only Mute, muting the
/// Bluetooth output, ducking, a volume strictly below the current one, an
/// input trim strictly below the one the input has and a change of strips
/// that only mutes, lowers or switches off do not; every other command does,
/// a new one included. With the current volume unknown every volume does,
/// with the chip's trims unknown every trim, and with the scene that plays
/// unknown every change of level.
[[nodiscard]] bool opensSound(const AudioCommand& command,
    std::optional<double> currentDb, const MixerChipState* chip = nullptr,
    const mixer::MixScene* playing = nullptr);

/// What a command refused for that reason is answered.
[[nodiscard]] DspError heldError(HoldReason reason) noexcept;

}  // namespace dsp
