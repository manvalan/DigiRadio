// uses-cert: stamp-file GOLD B97E-EC70-9620-B324
/// @file
/// What the listener hears on program v6: one input or the beep.
#pragma once

#include <array>
#include <expected>

#include "dsp/audio_settings.hpp"
#include "dsp/beep_route.hpp"
#include "dsp/core_probe_port.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/eq_bank_switch.hpp"
#include "dsp/input_strip_writer.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/mixer_types.hpp"
#include "dsp/path_command.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/source_crossfade.hpp"

namespace dsp {

/// The level the user gave each input, in the order of MixerInput.
using InputLevels = std::array<TrimGain, kMixerStripCount>;

/// What the desk uses. All must outlive it.
// uses-cert: stamp GOLD B363-56AE-DE25-A57F
struct DeskPorts {
    /// Writer of the beep and of the duck.
    SafeloadWriter& writer;
    /// Writer of the input strips and of their headroom.
    mixer::InputStripWriter& inputs;
    /// The equalizer, for the boost of the curve heard.
    const mixer::EqBankSwitch& banks;
    /// Asked before a change of source.
    const ICoreProbe& probe;
};

/// The input of a source that is not the beep.
[[nodiscard]] MixerInput inputOf(SourceIndex source);

/// Owner of the input volumes of the running program: the listened input is
/// the only open one, at the level the user gave it. It belongs to the task
/// that owns the bus. It never touches the source mute: a change asked while
/// the source is muted is heard at the unmute.
// uses-cert: stamp GOLD 2E80-91D0-388A-B9AA
class ListeningDesk {
public:
    /// The state of a downloaded program: the radio is listened, every input
    /// at 0 dB.
    explicit ListeningDesk(DeskPorts ports) noexcept;

    /// Crosses to the input of that source, or starts the beep over the input
    /// heard. A cross that fails is brought back at once. CoreNotRunning with
    /// the core stopped, and nothing is written.
    std::expected<void, DspError> listen(SourceIndex source);

    /// Gives an input its level, written now if it is the listened one. On a
    /// failure the level it had stays.
    std::expected<void, DspError> trim(const SetSourceTrim& wanted);

    /// Call after each download: the chip holds the scene of the image and
    /// nothing is part way. Nothing is written; the levels given are kept.
    void downloaded() noexcept;

    /// The levels given, held in the range of a trim.
    [[nodiscard]] InputLevels levels() const;

    /// Every strip as the program was last brought to hold it. The level of
    /// the speaker is not its own: it is the volume's.
    // uses-cert: stamp GOLD 0B52-E09F-F231-8A8C
    [[nodiscard]] const mixer::MixScene& scene() const noexcept
    {
        return scene_;
    }

    /// The input of the source listened.
    // uses-cert: stamp GOLD 9C4A-4E05-9703-5D67
    [[nodiscard]] MixerInput listened() const noexcept { return listened_; }

    /// Takes the scene another writer brought the program to: an input left
    /// open keeps its gain as the level given to it.
    void adopt(const mixer::MixScene& playing);

    /// Brings back a cross left part way, before another writes the strips.
    [[nodiscard]] std::expected<void, DspError> settle();

private:
    std::expected<void, DspError> listenTo(MixerInput input);
    std::expected<void, DspError> cross(MixerInput input);
    mixer::SourceChange changeTo(MixerInput input) const;

    DeskPorts ports_;
    mixer::SourceCrossfade crossfade_;
    BeepRoute beep_;
    mixer::MixScene scene_;
    std::array<mixer::ChannelGain, kMixerStripCount> levels_;
    MixerInput listened_ = MixerInput::Radio;
};

}  // namespace dsp
