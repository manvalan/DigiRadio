// uses-cert: stamp-file GOLD 4636-CAF2-F967-ABE1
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
    /// Wanted on, and the last try to switch it on was refused.
    Refused,
};

}  // namespace dsp::mixer
