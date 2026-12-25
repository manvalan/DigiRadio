// uses-cert: stamp-file GOLD DF43-2E5F-6723-3FC1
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

/// Owner of the input volumes of the running program: the listened input is
/// the only open one, at the level the user gave it. It belongs to the task
/// that owns the bus. It never touches the source mute: a change asked while
/// the source is muted is heard at the unmute.
// uses-cert: stamp GOLD C6D8-9D17-C5ED-E827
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

    /// Call after each download: the program listens to the radio again, at
    /// the level the radio was given. At 0 dB, the level of the image, it
    /// writes nothing.
    std::expected<void, DspError> restore();

    /// The levels given.
    // uses-cert: stamp GOLD D350-4B43-F9B7-EF51
    [[nodiscard]] const InputLevels& levels() const noexcept
    {
        return levels_;
    }

private:
    std::expected<void, DspError> listenTo(MixerInput input);
    std::expected<void, DspError> cross(MixerInput input);
    mixer::SourceChange changeTo(MixerInput input) const;
    void adopt(const mixer::SourceChange& change);

    DeskPorts ports_;
    mixer::SourceCrossfade crossfade_;
    BeepRoute beep_;
    mixer::MixScene scene_;
    InputLevels levels_;
    MixerInput listened_ = MixerInput::Radio;
};

}  // namespace dsp
