// uses-cert: stamp-file GOLD 5E02-C43B-552E-4E20
/// @file
/// Commands on the parametric EQ of the running program.
#pragma once

#include <expected>

#include "dsp/cell_map_v5_constants.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/eq_settings.hpp"
#include "dsp/run_state.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// Writes one EQ stage at a time. The five coefficients go in one safeload,
/// so they change in the same frame and no half-written filter ever runs.
/// With the core stopped a command gives CoreNotRunning and writes nothing.
// uses-cert: stamp GOLD 2CF1-58A3-C576-7740
class EqWriter {
public:
    /// Uses the writer and the run state, which must outlive this object.
    // uses-cert: stamp GOLD 72B8-3FB9-6F43-8A8D
    EqWriter(SafeloadWriter& writer, const IDspRunState& runState) noexcept
        : writer_(writer), runState_(runState) {}

    /// Makes the stage a peaking filter. The locked stage, or coefficients
    /// that do not fit in 8.24, are DspError::BadArgument.
    std::expected<void, DspError> setBand(
        EqStage stage, const EqBandSetting& setting);

    /// Puts back the filter the program ships with, in any stage.
    std::expected<void, DspError> restoreBand(EqStage stage);

private:
    std::expected<void, DspError> load(EqStage stage, const EqWords& words);

    SafeloadWriter& writer_;
    const IDspRunState& runState_;
};

}  // namespace dsp
