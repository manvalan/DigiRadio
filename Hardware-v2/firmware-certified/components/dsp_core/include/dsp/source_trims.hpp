// uses-cert: stamp-file GOLD 72C2-55B6-B4D5-86F4
/// @file
/// Level trims of the inputs.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/path_command.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// Writes the trim of one input, left then right.
// uses-cert: stamp GOLD 4802-F522-37AE-08BC
class SourceTrims {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD 3D9E-CB0E-2B2B-7FFF
    explicit SourceTrims(SafeloadWriter& writer) noexcept : writer_(writer) {}

    /// Sets the trim of the input.
    std::expected<void, DspError> set(const SetSourceTrim& wanted);

private:
    SafeloadWriter& writer_;
};

}  // namespace dsp
