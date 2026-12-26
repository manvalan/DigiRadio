// uses-cert: stamp-file GOLD 1207-B53A-FADB-F114
/// @file
/// The correction of one output.

#include "dsp/speaker_correction.hpp"

#include <algorithm>

namespace dsp {

// uses-cert: stamp GOLD 7CD8-5C9F-44AF-BA38
CorrectionStageCount correctionStages(MixerOutput output)
{
    return output == MixerOutput::BtSpeaker
               ? CorrectionStageCount::fixed(kSpeakerCorrectionStages)
               : CorrectionStageCount::fixed(kLineCorrectionStages);
}

// uses-cert: stamp GOLD A5CD-D01F-0DF3-D2D9
std::expected<SpeakerCorrection, CorrectionError> SpeakerCorrection::make(
    MixerOutput output, std::span<const BiquadCoeffs> stages)
{
    if (stages.size() > correctionStages(output).value()) {
        return std::unexpected(CorrectionError::TooManyStages);
    }
    SpeakerCorrection correction = flat(output);
    std::ranges::copy(stages, correction.stages_.begin());
    return correction;
}

// uses-cert: stamp GOLD 3867-2E51-B930-E944
std::expected<BiquadCoeffs, CorrectionError> SpeakerCorrection::stage(
    CorrectionStageIndex index) const
{
    if (index.value() >= stageCount().value()) {
        return std::unexpected(CorrectionError::NoSuchStage);
    }
    return stages_[index.value()];
}

}  // namespace dsp
