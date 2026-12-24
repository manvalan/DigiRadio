// uses-cert: stamp-file GOLD ED1A-653E-E005-B59C
/// @file
/// Loads the five words of one EQ stage into the running program.
#pragma once

#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/cell_map_v5_constants.hpp"
#include "dsp/core_probe_port.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/eq_settings.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// The only writer of the EQ cells. The five words go in one safeload, so
/// they change in the same frame, and are then read back. With the core
/// stopped it gives CoreNotRunning and writes nothing.
// uses-cert: stamp GOLD F7E7-2D5E-C505-7B74
class VerifiedStageWriter {
public:
    /// Uses the writer, the bus it writes on and the core probe, which must
    /// outlive this object.
    // uses-cert: stamp GOLD 4754-7150-3C0A-DE7D
    VerifiedStageWriter(SafeloadWriter& writer, IAdauBus& bus,
                        const ICoreProbe& probe) noexcept
        : writer_(writer), bus_(bus), probe_(probe) {}

    /// Puts the words in the cells of the stage. A cell that does not read
    /// back as written is DspError::ReadbackMismatch; a bus error is passed
    /// on.
    std::expected<void, DspError> write(EqStage stage, const EqWords& words);

private:
    [[nodiscard]] std::expected<void, DspError> verify(
        EqStage stage, const EqWords& words);

    SafeloadWriter& writer_;
    IAdauBus& bus_;
    const ICoreProbe& probe_;
};

}  // namespace dsp
