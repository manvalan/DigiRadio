// uses-cert: stamp-file GOLD B6E1-B133-A41F-3072
/// @file
/// Commands on the parametric EQ of the running program.

#include "dsp/eq_writer.hpp"

#include "dsp/biquad.hpp"
#include "dsp/eq_constants.hpp"
#include "dsp/eq_words.hpp"
#include "dsp/safeload.hpp"

namespace dsp {

// uses-cert: stamp GOLD BF65-DD84-01D4-4546
std::expected<void, DspError> EqWriter::setBand(
    EqStage stage, const EqBandSetting& setting)
{
    if (stage.locked()) {
        return std::unexpected(DspError::BadArgument);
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

// uses-cert: stamp GOLD AD99-A74C-230E-02C6
std::expected<void, DspError> EqWriter::restoreBand(EqStage stage)
{
    return requireRunning(probe_).and_then([this, stage] {
        return load(stage, kEqStageDefaults[stage.index()]);
    });
}

// uses-cert: stamp GOLD E08B-239C-9B40-6440
std::expected<void, DspError> EqWriter::load(
    EqStage stage, const EqWords& words)
{
    return planSafeload(kEqStageBase[stage.index()], words)
        .and_then([this](const SafeloadPlan& plan) {
            return writer_.apply(plan);
        });
}

}  // namespace dsp
