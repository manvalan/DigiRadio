// uses-cert: stamp-file GOLD 6A84-6843-1F7F-6C8E
/// @file
/// Carries out the sound commands on the running program.
#pragma once

#include <expected>

#include "dsp/audio_controls.hpp"
#include "dsp/sound_command.hpp"

namespace dsp {

/// Owner of the enhancements and dynamics. With the core stopped a command
/// gives CoreNotRunning and writes nothing.
// uses-cert: stamp GOLD 4BD5-4258-8EF4-B636
class SoundControls {
public:
    /// The ports and the audio controls must outlive this object.
    // uses-cert: stamp GOLD 3D0C-A0A1-0141-5A31
    SoundControls(AudioPorts ports, AudioControls& controls) noexcept
        : probe_(ports.probe), controls_(controls) {}

    /// Carries out one change.
    std::expected<void, DspError> run(const SoundCommand& command);

private:
    std::expected<void, DspError> apply(const SetLoudness& wanted);

    const ICoreProbe& probe_;
    AudioControls& controls_;
};

}  // namespace dsp
