// uses-cert: stamp-file GOLD 4087-C0BD-0BB4-C3EE
/// @file
/// Level trims of the inputs.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/path_command.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// Writes the trim of one input, left then right.
// uses-cert: stamp GOLD 3F4C-C848-B239-59EF
class SourceTrims {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD 557D-9B79-45A1-D2BE
    explicit SourceTrims(SafeloadWriter& writer) noexcept : writer_(writer) {}

    /// Sets the trim of the input.
    std::expected<void, DspError> set(const SetSourceTrim& wanted);

private:
    SafeloadWriter& writer_;
};

}  // namespace dsp
