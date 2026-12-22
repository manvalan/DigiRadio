// uses-cert: stamp-file GOLD 9C5A-6B35-E884-3BAC
/// @file
/// Why the crystal cannot be calibrated.
#pragma once

#include <cstdint>

namespace radio {

/// Reasons a calibration command does not go through.
enum class XtalError : std::uint8_t {
    /// The analog side is off: the chip was not touched.
    AnalogOff,
    /// The radio is playing and the request did not allow to interrupt it.
    Listening,
    /// The chip did not boot with the values asked for.
    BootFailed,
    /// A station could not be tuned.
    TuneFailed,
    /// Too few readings had a signal good enough.
    WeakSignal,
    /// The readings disagree among themselves.
    Unstable,
    /// The two stations disagree.
    StationsDisagree,
    /// The measure or the proposal is not plausible.
    OutOfLimits,
    /// The value could not be stored.
    SaveFailed,
    /// The radio failed otherwise.
    Radio,
};

}  // namespace radio
