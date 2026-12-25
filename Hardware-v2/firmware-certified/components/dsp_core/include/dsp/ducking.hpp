// uses-cert: stamp-file GOLD 9D79-D2D0-E264-567B
/// @file
/// Lowering of the programme under the beep.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/path_command.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// Writes the two duck gains; the chip ramps them.
// uses-cert: stamp GOLD 31AC-5FDA-E97C-41C0
class Ducking {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD FB9F-A2EE-8633-BDE2
    explicit Ducking(SafeloadWriter& writer) noexcept : writer_(writer) {}

    /// On lowers by the depth, Off goes back to unity.
    std::expected<void, DspError> set(const SetDucking& wanted);

private:
    SafeloadWriter& writer_;
};

}  // namespace dsp
