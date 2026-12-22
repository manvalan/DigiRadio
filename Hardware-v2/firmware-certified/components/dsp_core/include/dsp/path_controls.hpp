// uses-cert: stamp-file GOLD 080D-1E57-DDA2-AD24
/// @file
/// Carries out the path commands on the running program.
#pragma once

#include <expected>

#include "dsp/audio_controls.hpp"
#include "dsp/output_mute.hpp"
#include "dsp/path_command.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// Owner of the signal paths and outputs. With the core stopped a command
/// gives CoreNotRunning and writes nothing.
// uses-cert: stamp GOLD 8F9F-FECD-68FE-436D
class PathControls {
public:
    /// The ports must outlive this object.
    // uses-cert: stamp GOLD FF08-8D5C-D138-2DE3
    explicit PathControls(AudioPorts ports) noexcept
        : probe_(ports.probe),
          writer_(ports.bus, ports.delay),
          outputMute_(writer_) {}

    /// Carries out one change.
    std::expected<void, DspError> run(const PathCommand& command);

private:
    std::expected<void, DspError> apply(const SetOutputMute& wanted);

    const ICoreProbe& probe_;
    SafeloadWriter writer_;
    OutputMute outputMute_;
};

}  // namespace dsp
