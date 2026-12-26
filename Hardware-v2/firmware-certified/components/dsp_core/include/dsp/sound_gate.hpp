// uses-cert: stamp-file GOLD EAB8-066A-1CF7-C724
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

/// The master volume as the chip was read to hold it.
// uses-cert: stamp GOLD C001-5E54-29F8-BA67
class ChipVolume {
public:
    /// Takes the reading, in dB; silence may lie below any volume asked.
    // uses-cert: stamp GOLD 2B17-F41E-336E-01F3
    explicit ChipVolume(double decibels) noexcept : decibels_(decibels) {}

    /// dB.
    // uses-cert: stamp GOLD BCEF-5317-3BD4-5684
    [[nodiscard]] double decibels() const noexcept { return decibels_; }

private:
    double decibels_;
};

/// The levels the gate judges a change against: each one nothing while it is
/// not known of the program running, that is until the chip has been read
/// since it last started.
// uses-cert: stamp GOLD 8482-3BDD-9D6C-A142
struct HeldLevels {
    /// Master volume.
    std::optional<ChipVolume> volume;
    /// Trims of the inputs and output mute. The trims of program v6 are the
    /// levels the firmware gives the inputs, which it writes on every new
    /// program before the program counts as running.
    std::optional<MixerChipState> mixer;
    /// The strips of the running program as last written.
    std::optional<mixer::MixScene> playing;
};

/// Whether the command could open or raise the sound. Only Mute, muting the
/// Bluetooth output, ducking, a volume strictly below the current one, an
/// input trim strictly below the one the input has and a change of strips
/// that only mutes, lowers or switches off do not; every other command does,
/// a new one included. With the current volume unknown every volume does,
/// with the mixer unknown every trim, and with the strips unknown every
/// change of a level.
[[nodiscard]] bool opensSound(
    const AudioCommand& command, const HeldLevels& levels);

/// What of a command that opensSound may still be carried out: of a change
/// of strips the changes that only mute, lower or switch off; nothing of any
/// other command, and nothing when there is no such change.
/// Precondition: at most one change of each kind for each strip, since each
/// is judged against what plays before the request; the codec keeps this by
/// refusing a body that lists a strip twice.
[[nodiscard]] std::optional<AudioCommand> closingPartOf(
    const AudioCommand& command, const HeldLevels& levels);

/// What a command refused for that reason is answered.
[[nodiscard]] DspError heldError(HoldReason reason) noexcept;

}  // namespace dsp
