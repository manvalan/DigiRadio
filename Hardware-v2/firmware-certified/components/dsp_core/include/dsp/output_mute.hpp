// uses-cert: stamp-file GOLD 77FF-13FF-9898-3316
/// @file
/// Mute of the Bluetooth output.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/sound_modes.hpp"

namespace dsp {

/// Writes the two output mute cells; the volume is not touched.
// uses-cert: stamp GOLD E5A7-20C5-B5D4-F231
class OutputMute {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD A157-86B3-0DDA-DA89
    explicit OutputMute(SafeloadWriter& writer) noexcept : writer_(writer) {}

    /// Closes or opens both channels.
    std::expected<void, DspError> set(MuteState state);

private:
    SafeloadWriter& writer_;
};

}  // namespace dsp
