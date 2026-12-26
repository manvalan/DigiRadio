// uses-cert: stamp-file GOLD 0F16-8322-DC4A-837F
/// @file
/// The correction of an output into its stages.

#include "dsp/speaker_correction_writer.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

#include "dsp/cell_map_v6_constants.hpp"
#include "dsp/stage_load.hpp"

namespace dsp::mixer {

static_assert(v6::kOutEqBluetoothStageCount == kSpeakerCorrectionStages);
static_assert(v6::kOutEqToslinkStageCount == kLineCorrectionStages);
static_assert(v6::kOutEqEsp32StageCount == kLineCorrectionStages);

namespace {

using Done = std::expected<void, DspError>;

/// First cell of each stage of the output.
// uses-cert: stamp GOLD B024-10BB-BE0B-CDB4
std::span<const std::uint16_t> stagesOf(MixerOutput output)
{
    if (output == MixerOutput::BtSpeaker) {
        return v6::kOutEqBluetoothBase;
    }
    return output == MixerOutput::Toslink
        ? std::span<const std::uint16_t>{v6::kOutEqToslinkBase}
        : std::span<const std::uint16_t>{v6::kOutEqEsp32Base};
}

}  // namespace

// uses-cert: stamp GOLD 2942-B4B6-D591-F404
std::expected<void, DspError> SpeakerCorrectionWriter::load(
    const SpeakerCorrection& correction, MuteState held)
{
    const MixerOutput output = correction.output();
    return ports_.outputs.mute(output, MuteState::Muted)
        .and_then(
            [this, &correction] { return loadStages(correction); })
        .and_then([this, output, held]() -> Done {
            if (held == MuteState::Muted) {
                return {};
            }
            return ports_.outputs.mute(output, held);
        });
}

// uses-cert: stamp GOLD DB75-DAF6-64CB-6B02
std::expected<void, DspError> SpeakerCorrectionWriter::loadStages(
    const SpeakerCorrection& correction)
{
    const auto cells = stagesOf(correction.output());
    for (std::size_t at = 0; at < cells.size(); ++at) {
        const auto index = *CorrectionStageIndex::make(
            static_cast<std::uint8_t>(at));
        const Done done = loadStage({ports_.writer, ports_.bus}, cells[at],
            correction.stage(index)->words());
        if (!done) {
            return done;
        }
    }
    return {};
}

}  // namespace dsp::mixer
