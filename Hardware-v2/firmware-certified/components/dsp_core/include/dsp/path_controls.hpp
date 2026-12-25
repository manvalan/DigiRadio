// uses-cert: stamp-file GOLD C1BA-FCD8-6273-C994
/// @file
/// Carries out the path commands on the running program.
#pragma once

#include <expected>

#include "dsp/audio_controls.hpp"
#include "dsp/listening_desk.hpp"
#include "dsp/mixer_chip_state.hpp"
#include "dsp/path_command.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/silent_section.hpp"

namespace dsp {

/// Owner of the signal paths and outputs. With the core stopped a command
/// gives CoreNotRunning and writes nothing.
// uses-cert: stamp GOLD 74B8-9FAE-39C4-EB10
class PathControls {
public:
    /// The ports, the audio controls and the desk must outlive this object.
    // uses-cert: stamp GOLD DF12-F8C6-731E-B0B6
    PathControls(AudioPorts ports, AudioControls& controls,
                 ListeningDesk& desk) noexcept
        : desk_(desk),
          probe_(ports.probe),
          bus_(ports.bus),
          writer_(ports.bus, ports.delay),
          silent_(writer_, ports.delay, controls) {}

    /// Carries out one change.
    std::expected<void, DspError> run(const PathCommand& command);

    /// The levels of the inputs and the output mute the chip holds;
    /// CoreNotRunning with the core stopped. It writes nothing.
    [[nodiscard]] std::expected<MixerChipState, DspError> mixerChipState()
        const;

private:
    /// Keeps the scene of the desk in step with the mute written.
    void noteSpeakerMute(MuteState state);
    std::expected<void, DspError> apply(const SetOutputMute& wanted);
    std::expected<void, DspError> apply(const SetSourceTrim& wanted);
    std::expected<void, DspError> apply(const SetDucking& wanted);
    std::expected<void, DspError> apply(const SelectTestSignal& wanted);
    std::expected<void, DspError> apply(const SetToslinkDelay& wanted);

    ListeningDesk& desk_;
    const ICoreProbe& probe_;
    IAdauBus& bus_;
    SafeloadWriter writer_;
    SilentSection silent_;
};

}  // namespace dsp
