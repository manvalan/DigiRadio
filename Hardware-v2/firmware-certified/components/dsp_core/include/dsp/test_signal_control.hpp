// uses-cert: stamp-file GOLD 53B8-B128-604A-F4DE
/// @file
/// Speaker test: programme, tone or pink noise.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/sound_modes.hpp"

namespace dsp {

/// Runs the wanted source, stops the other and selects the output. A
/// download of the program always comes back to the programme.
// uses-cert: stamp GOLD 9D83-64B0-1309-E278
class TestSignalControl {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD 940D-9194-3A8E-3982
    explicit TestSignalControl(SafeloadWriter& writer) noexcept
        : writer_(writer) {}

    /// Selects the signal.
    std::expected<void, DspError> select(TestSignal signal);

private:
    std::expected<void, DspError> runSources(TestSignal signal);

    SafeloadWriter& writer_;
};

}  // namespace dsp
