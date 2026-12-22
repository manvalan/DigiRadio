// uses-cert: stamp-file GOLD 1A39-1B61-6F81-F31F
/// @file
/// Carries out the path commands on the running program.
#pragma once

#include <expected>

#include "dsp/audio_controls.hpp"
#include "dsp/path_command.hpp"
#include "dsp/path_state.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/silent_section.hpp"

namespace dsp {

/// Owner of the signal paths and outputs. With the core stopped a command
/// gives CoreNotRunning and writes nothing.
// uses-cert: stamp GOLD 7955-2820-805E-B9E6
class PathControls {
public:
    /// The ports and the audio controls must outlive this object.
    // uses-cert: stamp GOLD 83C5-D3E6-5B7B-B3F3
    PathControls(AudioPorts ports, AudioControls& controls) noexcept
        : probe_(ports.probe),
          writer_(ports.bus, ports.delay),
          silent_(writer_, ports.delay, controls) {}

    /// Carries out one change.
    std::expected<void, DspError> run(const PathCommand& command);

    /// The output mute and test signal last written with success.
    // uses-cert: stamp GOLD 548E-D6A9-6767-B220
    [[nodiscard]] PathState state() const noexcept { return state_; }

    /// Goes back to the state of a program just downloaded.
    // uses-cert: stamp GOLD 7355-2F96-D6C2-33D2
    void forget() noexcept { state_ = {}; }

private:
    std::expected<void, DspError> apply(const SetOutputMute& wanted);
    std::expected<void, DspError> apply(const SetSourceTrim& wanted);
    std::expected<void, DspError> apply(const SetDucking& wanted);
    std::expected<void, DspError> apply(const SelectTestSignal& wanted);
    std::expected<void, DspError> apply(const SetToslinkDelay& wanted);

    const ICoreProbe& probe_;
    SafeloadWriter writer_;
    SilentSection silent_;
    PathState state_;
};

}  // namespace dsp
