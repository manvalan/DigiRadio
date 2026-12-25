// uses-cert: stamp-file GOLD 07ED-CF53-1B75-7E90
/// @file
/// Delay of the TOSLINK output.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/silent_section.hpp"
#include "dsp/sound_values.hpp"

namespace dsp {

/// Writes the delay of both channels under the source mute, since a delay
/// that changes while playing clicks.
// uses-cert: stamp GOLD 143D-EAA8-D2D5-0503
class ToslinkDelayControl {
public:
    /// Uses both, which must outlive this object.
    // uses-cert: stamp GOLD CF7F-8EB1-CBC8-8F38
    ToslinkDelayControl(
        SafeloadWriter& writer, SilentSection& silent) noexcept
        : writer_(writer), silent_(silent) {}

    /// Sets the delay; see SilentSection for failures.
    std::expected<void, DspError> set(ToslinkDelay delay);

private:
    SafeloadWriter& writer_;
    SilentSection& silent_;
};

}  // namespace dsp
