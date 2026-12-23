// uses-cert: stamp-file GOLD F316-0A9A-E6FC-A189
/// @file
/// Carries out the sound commands on the running program.
#pragma once

#include <expected>

#include "dsp/audio_controls.hpp"
#include "dsp/enhancement_applier.hpp"
#include "dsp/enhancements_read.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/silent_section.hpp"
#include "dsp/sound_command.hpp"

namespace dsp {

/// Owner of the enhancements and dynamics. With the core stopped a command
/// gives CoreNotRunning and writes nothing.
// uses-cert: stamp GOLD 62BF-A32B-642E-BAC7
class SoundControls {
public:
    /// The ports, the audio controls and the applier must outlive this
    /// object.
    // uses-cert: stamp GOLD 6F64-472E-C2F7-FF2B
    SoundControls(AudioPorts ports, AudioControls& controls,
                  EnhancementApplier& enhancements) noexcept
        : probe_(ports.probe),
          bus_(ports.bus),
          controls_(controls),
          enhancements_(enhancements),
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
    EnhancementApplier& enhancements_;
    SafeloadWriter writer_;
    SilentSection silent_;
};

}  // namespace dsp
