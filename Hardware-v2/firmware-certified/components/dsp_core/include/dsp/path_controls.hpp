// uses-cert: stamp-file GOLD E456-BD57-6345-37D8
/// @file
/// Carries out the path commands on the running program.
#pragma once

#include <expected>

#include "dsp/audio_controls.hpp"
#include "dsp/mixer_chip_state.hpp"
#include "dsp/path_command.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/silent_section.hpp"

namespace dsp {

/// Owner of the signal paths and outputs. With the core stopped a command
/// gives CoreNotRunning and writes nothing.
// uses-cert: stamp GOLD 836C-8E79-F543-39C9
class PathControls {
public:
    /// The ports and the audio controls must outlive this object.
    // uses-cert: stamp GOLD 4D59-2DC0-5005-6113
    PathControls(AudioPorts ports, AudioControls& controls) noexcept
        : probe_(ports.probe),
          bus_(ports.bus),
          writer_(ports.bus, ports.delay),
          silent_(writer_, ports.delay, controls) {}

    /// Carries out one change.
    std::expected<void, DspError> run(const PathCommand& command);

    /// The trims and the output mute the chip holds; CoreNotRunning with the
    /// core stopped. It writes nothing.
    [[nodiscard]] std::expected<MixerChipState, DspError> mixerChipState()
        const;

private:
    std::expected<void, DspError> apply(const SetOutputMute& wanted);
    std::expected<void, DspError> apply(const SetSourceTrim& wanted);
    std::expected<void, DspError> apply(const SetDucking& wanted);
    std::expected<void, DspError> apply(const SelectTestSignal& wanted);
    std::expected<void, DspError> apply(const SetToslinkDelay& wanted);

    const ICoreProbe& probe_;
    IAdauBus& bus_;
    SafeloadWriter writer_;
    SilentSection silent_;
};

}  // namespace dsp
