// uses-cert: stamp-file GOLD 3508-1065-C9F9-6F42
/// @file
/// The bass enhancer (Super Bass) of the program.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/sound_command.hpp"

namespace dsp {

/// Writes the intensity, then the switch.
// uses-cert: stamp GOLD 4A0D-2C57-EBDE-F638
class BassEnhancer {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD 73D5-9074-E8A4-365A
    explicit BassEnhancer(SafeloadWriter& writer) noexcept
        : writer_(writer) {}

    /// Makes the enhancer what `wanted` says.
    std::expected<void, DspError> set(const SetBassEnhancer& wanted);

private:
    SafeloadWriter& writer_;
};

}  // namespace dsp
