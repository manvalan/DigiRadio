// uses-cert: stamp-file GOLD EBEB-45F8-8C26-6B6F
/// @file
/// Carries out the sound commands on the running program.
#pragma once

#include <expected>

#include "dsp/audio_controls.hpp"
#include "dsp/enhancements_read.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/silent_section.hpp"
#include "dsp/sound_command.hpp"

namespace dsp {

/// Owner of the enhancements and dynamics. With the core stopped a command
/// gives CoreNotRunning and writes nothing.
// uses-cert: stamp GOLD 9D87-197B-9068-18A7
class SoundControls {
public:
    /// The ports and the audio controls must outlive this object.
    // uses-cert: stamp GOLD 9D47-3F06-972C-E366
    SoundControls(AudioPorts ports, AudioControls& controls) noexcept
        : probe_(ports.probe),
          bus_(ports.bus),
          controls_(controls),
          writer_(ports.bus, ports.delay),
          silent_(writer_, ports.delay, controls) {}

    /// Carries out one change.
    std::expected<void, DspError> run(const SoundCommand& command);

    /// What the chip holds now; see readEnhancements. It writes nothing.
    [[nodiscard]] std::expected<EnhancementLevels, DspError>
    enhancements() const;

private:
    std::expected<void, DspError> apply(const SetLoudness& wanted);
    std::expected<void, DspError> apply(const SetBassEnhancer& wanted);
    std::expected<void, DspError> apply(const SetBassBoost& wanted);
    std::expected<void, DspError> apply(const SetSpread& wanted);
    std::expected<void, DspError> apply(const SetMatrix& wanted);
    std::expected<void, DspError> apply(const LoadCompressor& wanted);

    const ICoreProbe& probe_;
    IAdauBus& bus_;
    AudioControls& controls_;
    SafeloadWriter writer_;
    SilentSection silent_;
};

}  // namespace dsp
