// uses-cert: stamp-file GOLD 78B7-35EC-98C5-E0CC
/// @file
/// Loads the five words of one EQ stage into the running program.
#pragma once

#include <expected>

#include "dsp/cell_map_v5_constants.hpp"
#include "dsp/core_probe_port.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/eq_settings.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// The only writer of the EQ cells. The five words go in one safeload, so
/// they change in the same frame. With the core stopped it gives
/// CoreNotRunning and writes nothing.
// uses-cert: stamp GOLD 3E60-67FD-7E12-B9C8
class VerifiedStageWriter {
public:
    /// Uses the writer and the core probe, which must outlive this object.
    // uses-cert: stamp GOLD 8E78-E03A-FDF3-32DA
    VerifiedStageWriter(
        SafeloadWriter& writer, const ICoreProbe& probe) noexcept
        : writer_(writer), probe_(probe) {}

    /// Puts the words in the cells of the stage.
    std::expected<void, DspError> write(EqStage stage, const EqWords& words);

private:
    SafeloadWriter& writer_;
    const ICoreProbe& probe_;
};

}  // namespace dsp
