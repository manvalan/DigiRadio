// uses-cert: stamp-file GOLD 020F-BF6E-A249-AFD5
/// @file
/// Loads the five words of one EQ stage into the running program.

#include "dsp/verified_stage_writer.hpp"

#include <cstdint>

#include "dsp/cell_read.hpp"
#include "dsp/safeload.hpp"

namespace dsp {

// uses-cert: stamp GOLD C671-9515-C7A4-FF58
std::expected<void, DspError> VerifiedStageWriter::write(
    EqStage stage, const EqWords& words)
{
    return requireRunning(probe_)
        .and_then([stage, &words] {
            return planSafeload(kEqStageBase[stage.index()], words);
        })
        .and_then([this](const SafeloadPlan& plan) {
            return writer_.apply(plan);
        })
        .and_then([this, stage, &words] { return verify(stage, words); });
}

// uses-cert: stamp GOLD B6F6-EEB3-3892-D14A
std::expected<void, DspError> VerifiedStageWriter::verify(
    EqStage stage, const EqWords& words)
{
    std::uint16_t cell = kEqStageBase[stage.index()];
    for (const std::int32_t word : words) {
        const auto held = readCellWord(bus_, cell++);
        if (!held) {
            return std::unexpected(held.error());
        }
        if (*held != word) {
            return std::unexpected(DspError::ReadbackMismatch);
        }
    }
    return {};
}

}  // namespace dsp
