// uses-cert: stamp-file GOLD 97E5-682D-3F44-5BC9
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
// uses-cert: stamp GOLD 5384-80DF-7207-B5C9
class ToslinkDelayControl {
public:
    /// Uses both, which must outlive this object.
    // uses-cert: stamp GOLD A9F3-D472-D49F-8460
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
