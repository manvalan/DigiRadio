// uses-cert: stamp-file GOLD 4C4B-BC42-6066-622E
/// @file
/// Commands on the parametric EQ of the running program.

#include "dsp/eq_writer.hpp"

#include "dsp/biquad.hpp"
#include "dsp/eq_constants.hpp"
#include "dsp/eq_words.hpp"
#include "dsp/safeload.hpp"

namespace dsp {

// uses-cert: stamp GOLD B78A-F4E6-72BE-6435
std::expected<void, DspError> EqWriter::setBand(
    EqStage stage, const EqBandSetting& setting)
{
    if (stage.locked()) {
        return std::unexpected(DspError::BadArgument);
    }
    if (setting.gainDb() == 0) {
        return restoreBand(stage);
    }
    return requireRunning(probe_)
        .and_then([&setting] {
            return eqWords(peaking(kEqSampleRateHz, setting.centerHz(),
                                   setting.q(), setting.gainDb()));
        })
        .and_then([this, stage](const EqWords& words) {
            return load(stage, words);
        });
}

// uses-cert: stamp GOLD 4BA4-0591-C298-C3F0
std::expected<void, DspError> EqWriter::restoreBand(EqStage stage)
{
    return requireRunning(probe_).and_then([this, stage] {
        return load(stage, kEqStageDefaults[stage.index()]);
    });
}

// uses-cert: stamp GOLD 21B8-E272-BC06-7D6F
std::expected<void, DspError> EqWriter::load(
    EqStage stage, const EqWords& words)
{
    return planSafeload(kEqStageBase[stage.index()], words)
        .and_then([this](const SafeloadPlan& plan) {
            return writer_.apply(plan);
        });
}

}  // namespace dsp
