// uses-cert: stamp-file GOLD 0E38-B915-F10F-0ABD
/// @file
/// What the optical output is known to be.
#pragma once

#include <cstdint>

namespace dsp::mixer {

/// What the optical output is known to be, for health.
enum class OpticalState : std::uint8_t {
    /// Not commanded yet, or the chip did not confirm.
    Unknown,
    Off,
    On,
};

}  // namespace dsp::mixer
