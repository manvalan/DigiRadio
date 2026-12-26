// uses-cert: stamp-file GOLD 470D-6FD8-7794-FA2E
/// @file
/// Writes the correction stages of one output, under its mute.
#pragma once

#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/output_strip_writer.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/sound_modes.hpp"
#include "dsp/speaker_correction.hpp"

namespace dsp::mixer {

/// What the writer of the corrections uses. All must outlive it.
// uses-cert: stamp GOLD F7E3-F935-6586-B277
struct CorrectionPorts {
    /// Writer of the cells.
    SafeloadWriter& writer;
    /// Reads the stages back.
    IAdauBus& bus;
    /// Writer of the mute of the output.
    OutputStripWriter& outputs;
};

/// Mutes the output, loads every stage it has and reads it back, then lifts
/// the mute it closed. The stages never change while the output sounds.
// uses-cert: stamp GOLD D20A-624A-C931-C6D5
class SpeakerCorrectionWriter {
public:
    /// Uses the ports.
    // uses-cert: stamp GOLD B803-3ED3-428F-2704
    explicit SpeakerCorrectionWriter(CorrectionPorts ports) noexcept
        : ports_(ports) {}

    /// Loads the stages of the output of the correction. `held` is the mute
    /// the output has now, and is what it ends with. On a failure the
    /// output stays muted, with stages of both corrections.
    [[nodiscard]] std::expected<void, DspError> load(
        const SpeakerCorrection& correction, MuteState held);

private:
    std::expected<void, DspError> loadStages(
        const SpeakerCorrection& correction);

    CorrectionPorts ports_;
};

}  // namespace dsp::mixer
