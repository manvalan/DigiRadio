// uses-cert: stamp-file GOLD 9667-8420-69F2-2B0D
/// @file
/// Loads the five words of one EQ stage into the running program.

#include "dsp/verified_stage_writer.hpp"

#include "dsp/safeload.hpp"

namespace dsp {

// uses-cert: stamp GOLD 8BCC-A358-FF0C-A2D3
std::expected<void, DspError> VerifiedStageWriter::write(
    EqStage stage, const EqWords& words)
{
    return requireRunning(probe_)
        .and_then([stage, &words] {
            return planSafeload(kEqStageBase[stage.index()], words);
        })
        .and_then([this](const SafeloadPlan& plan) {
            return writer_.apply(plan);
        });
}

}  // namespace dsp
