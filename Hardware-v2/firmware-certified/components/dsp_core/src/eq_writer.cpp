// uses-cert: stamp-file GOLD C8FB-82C0-23E6-2145
/// @file
/// Commands on the parametric EQ of the running program.

#include "dsp/eq_writer.hpp"

#include "dsp/biquad.hpp"
#include "dsp/eq_constants.hpp"
#include "dsp/eq_words.hpp"
#include "dsp/safeload.hpp"

namespace dsp {

// uses-cert: stamp GOLD 7540-7EAC-B98A-91E0
std::expected<void, DspError> EqWriter::setBand(
    EqStage stage, const EqBandSetting& setting)
{
    if (stage.locked()) {
        return std::unexpected(DspError::BadArgument);
    }
    return requireRunning(runState_)
        .and_then([&setting] {
            return eqWords(peaking(kEqSampleRateHz, setting.centerHz(),
                                   setting.q(), setting.gainDb()));
        })
        .and_then([this, stage](const EqWords& words) {
            return load(stage, words);
        });
}

// uses-cert: stamp GOLD F756-35AE-01DB-5640
std::expected<void, DspError> EqWriter::restoreBand(EqStage stage)
{
    return requireRunning(runState_).and_then([this, stage] {
        return load(stage, kEqStageDefaults[stage.index()]);
    });
}

// uses-cert: stamp GOLD EAA7-C086-C312-3779
std::expected<void, DspError> EqWriter::load(
    EqStage stage, const EqWords& words)
{
    return planSafeload(kEqStageBase[stage.index()], words)
        .and_then([this](const SafeloadPlan& plan) {
            return writer_.apply(plan);
        });
}

}  // namespace dsp
