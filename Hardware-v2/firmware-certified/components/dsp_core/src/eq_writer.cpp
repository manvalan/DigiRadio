// uses-cert: stamp-file GOLD 060E-0CD0-9BA4-44C4
/// @file
/// Commands on the parametric EQ of the running program.

#include "dsp/eq_writer.hpp"

#include "dsp/biquad.hpp"
#include "dsp/eq_constants.hpp"
#include "dsp/eq_words.hpp"

namespace dsp {

// uses-cert: stamp GOLD 6920-B15D-2484-4808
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

// uses-cert: stamp GOLD 2B52-0273-C160-4991
std::expected<void, DspError> EqWriter::restoreBand(EqStage stage)
{
    return stages_.write(stage, kEqStageDefaults[stage.index()]);
}

}  // namespace dsp
