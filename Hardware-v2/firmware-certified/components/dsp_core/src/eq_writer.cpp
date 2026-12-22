// uses-cert: stamp-file GOLD F47E-4EF9-D06E-C1A8
/// @file
/// Commands on the parametric EQ of the running program.

#include "dsp/eq_writer.hpp"

#include "dsp/biquad.hpp"
#include "dsp/eq_constants.hpp"
#include "dsp/eq_words.hpp"

namespace dsp {

// uses-cert: stamp GOLD 48A2-B920-B6FB-39D5
std::expected<void, DspError> EqWriter::setBand(
    EqStage stage, const EqBandSetting& setting)
{
    if (stage.locked()) {
        return std::unexpected(DspError::BadArgument);
    }
    if (setting.gainDb() == 0) {
        return restoreBand(stage);
    }
    return eqWords(peaking(kEqSampleRateHz, setting.centerHz(), setting.q(),
                           setting.gainDb()))
        .and_then([this, stage](const EqWords& words) {
            return stages_.write(stage, words);
        });
}

// uses-cert: stamp GOLD 2501-53FC-4443-ECFE
std::expected<void, DspError> EqWriter::restoreBand(EqStage stage)
{
    return stages_.write(stage, kEqStageDefaults[stage.index()]);
}

}  // namespace dsp
