// uses-cert: stamp-file GOLD C92C-896B-BC36-14B0
/// @file
/// The beep of program v6 over the programme.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/sound_modes.hpp"

namespace dsp {

/// Lowers the programme and opens the beep gate, and undoes both. No input
/// is touched: the beep enters the duck mix, after the inputs.
// uses-cert: stamp GOLD 1C41-E923-864A-2BF8
class BeepRoute {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD BE33-F352-3534-3818
    explicit BeepRoute(SafeloadWriter& writer) noexcept : writer_(writer) {}

    /// Ducks the programme by kBeepDuckDb, then opens the gate.
    std::expected<void, DspError> start();

    /// Closes the gate; the programme stays as low as it is.
    std::expected<void, DspError> stop();

    /// Brings the programme back up if start() lowered it; else it writes
    /// nothing. After a failure it can be asked again.
    std::expected<void, DspError> release();

    /// Call after each download: nothing is lowered. It writes nothing.
    // uses-cert: stamp GOLD F4B8-A8D1-E750-3988
    void reset() noexcept { ducked_ = false; }

private:
    std::expected<void, DspError> duck(DuckState state);

    SafeloadWriter& writer_;
    bool ducked_ = false;
};

}  // namespace dsp
