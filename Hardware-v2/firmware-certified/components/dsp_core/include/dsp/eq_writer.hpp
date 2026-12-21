// uses-cert: stamp-file GOLD 0AE4-A82D-EEC2-9156
/// @file
/// Commands on the parametric EQ of the running program.
#pragma once

#include <expected>

#include "dsp/cell_map_v5_constants.hpp"
#include "dsp/core_probe_port.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/eq_settings.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// Writes one EQ stage at a time. The five coefficients go in one safeload,
/// so they change in the same frame and no half-written filter ever runs.
/// With the core stopped a command gives CoreNotRunning and writes nothing.
// uses-cert: stamp GOLD E726-9565-8A40-861B
class EqWriter {
public:
    /// Uses the writer and the core probe, which must outlive this object.
    // uses-cert: stamp GOLD 9FC3-A340-7D84-CC6F
    EqWriter(SafeloadWriter& writer, const ICoreProbe& probe) noexcept
        : writer_(writer), probe_(probe) {}

    /// Makes the stage a peaking filter. The locked stage, or coefficients
    /// that do not fit in 8.24, are DspError::BadArgument.
    std::expected<void, DspError> setBand(
        EqStage stage, const EqBandSetting& setting);

    /// Puts back the filter the program ships with, in any stage.
    std::expected<void, DspError> restoreBand(EqStage stage);

private:
    std::expected<void, DspError> load(EqStage stage, const EqWords& words);

    SafeloadWriter& writer_;
    const ICoreProbe& probe_;
};

}  // namespace dsp
