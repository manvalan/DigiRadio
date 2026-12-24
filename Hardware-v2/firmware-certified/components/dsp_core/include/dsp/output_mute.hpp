// uses-cert: stamp-file GOLD 3DDF-EF49-5CE2-89B2
/// @file
/// Mute of the Bluetooth output.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/sound_modes.hpp"

namespace dsp {

/// Writes the two output mute cells; the volume is not touched.
// uses-cert: stamp GOLD 09C8-022C-D9AC-06C4
class OutputMute {
public:
    /// Uses the writer, which must outlive this object.
    // uses-cert: stamp GOLD 27CE-D0A0-71C7-5CD4
    explicit OutputMute(SafeloadWriter& writer) noexcept : writer_(writer) {}

    /// Closes or opens both channels.
    std::expected<void, DspError> set(MuteState state);

private:
    SafeloadWriter& writer_;
};

}  // namespace dsp
