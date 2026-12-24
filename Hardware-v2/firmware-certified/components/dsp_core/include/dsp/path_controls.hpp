// uses-cert: stamp-file GOLD C11B-A6FD-8AE7-5F6C
/// @file
/// Carries out the path commands on the running program.
#pragma once

#include <expected>

#include "dsp/audio_controls.hpp"
#include "dsp/path_command.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/silent_section.hpp"

namespace dsp {

/// Owner of the signal paths and outputs. With the core stopped a command
/// gives CoreNotRunning and writes nothing.
// uses-cert: stamp GOLD 9213-6632-F989-83AF
class PathControls {
public:
    /// The ports and the audio controls must outlive this object.
    // uses-cert: stamp GOLD 30AC-78EE-4F67-6BA9
    PathControls(AudioPorts ports, AudioControls& controls) noexcept
        : probe_(ports.probe),
          writer_(ports.bus, ports.delay),
          silent_(writer_, ports.delay, controls) {}

    /// Carries out one change.
    std::expected<void, DspError> run(const PathCommand& command);

private:
    std::expected<void, DspError> apply(const SetOutputMute& wanted);
    std::expected<void, DspError> apply(const SetSourceTrim& wanted);
    std::expected<void, DspError> apply(const SetDucking& wanted);
    std::expected<void, DspError> apply(const SelectTestSignal& wanted);
    std::expected<void, DspError> apply(const SetToslinkDelay& wanted);

    const ICoreProbe& probe_;
    SafeloadWriter writer_;
    SilentSection silent_;
};

}  // namespace dsp
