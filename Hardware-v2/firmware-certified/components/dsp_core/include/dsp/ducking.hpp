// uses-cert: stamp-file GOLD 7D33-CB3C-E5E1-5CB5
/// @file
/// Lowering of the programme under the beep.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/path_command.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// Writes the two duck gains; the chip ramps them.
// uses-cert: stamp GOLD C568-3E01-D1F3-6E76
class Ducking {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD 6FB6-FB1B-7AA8-7DD5
    explicit Ducking(SafeloadWriter& writer) noexcept : writer_(writer) {}

    /// On lowers by the depth, Off goes back to unity.
    std::expected<void, DspError> set(const SetDucking& wanted);

private:
    SafeloadWriter& writer_;
};

}  // namespace dsp
