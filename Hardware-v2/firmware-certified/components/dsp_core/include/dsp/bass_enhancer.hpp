// uses-cert: stamp-file GOLD 0931-2069-BCB6-E765
/// @file
/// The bass enhancer (Super Bass) of the program.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/sound_command.hpp"

namespace dsp {

/// Writes the intensity, then the switch.
// uses-cert: stamp GOLD ADC5-C582-084A-3C60
class BassEnhancer {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD 4950-A594-370A-376F
    explicit BassEnhancer(SafeloadWriter& writer) noexcept
        : writer_(writer) {}

    /// Makes the enhancer what `wanted` says.
    std::expected<void, DspError> set(const SetBassEnhancer& wanted);

private:
    SafeloadWriter& writer_;
};

}  // namespace dsp
