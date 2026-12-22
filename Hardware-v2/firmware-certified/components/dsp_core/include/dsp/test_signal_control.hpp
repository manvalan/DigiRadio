// uses-cert: stamp-file GOLD 87EA-78C2-CD99-9533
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
// uses-cert: stamp GOLD 9444-DB6E-9694-40F8
class TestSignalControl {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD 0641-0E76-6280-E4C6
    explicit TestSignalControl(SafeloadWriter& writer) noexcept
        : writer_(writer) {}

    /// Selects the signal.
    std::expected<void, DspError> select(TestSignal signal);

private:
    std::expected<void, DspError> runSources(TestSignal signal);

    SafeloadWriter& writer_;
};

}  // namespace dsp
