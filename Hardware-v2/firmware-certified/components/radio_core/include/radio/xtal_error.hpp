// uses-cert: stamp-file GOLD A27E-DF15-ACB8-3560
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
    /// The job was cancelled: by a person, an update or the standby.
    Cancelled,
};

}  // namespace radio
