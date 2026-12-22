// uses-cert: stamp-file GOLD 7967-3CF7-3C59-8BDA
/// @file
/// Errors of the Si4684 radio code, and the result type it returns.
#pragma once

#include <cstdint>
#include <expected>

namespace radio {

/// Reasons why a radio operation fails.
enum class RadioError : std::uint8_t {
    /// The chip did not become ready in time.
    Timeout,
    /// The chip does not answer: the bus reads only ones.
    ChipMute,
    /// The chip answered with its command error flag set.
    CommandRejected,
    /// The reply is too short or does not have the expected layout.
    BadReply,
    /// The caller passed a value the chip cannot use.
    BadArgument,
    /// The reply is not ready yet: the clear-to-send flag is still low.
    NotReady,
    /// The firmware image is not there.
    ImageMissing,
    /// The firmware image is there but its check value is wrong.
    ImageCorrupt,
    /// The chip has not booted its firmware.
    NotBooted,
    /// The loaded firmware is for the other band.
    WrongBand,
    /// The bus to the chip failed.
    Bus,
    /// A control line of the chip failed.
    Gpio,
    /// The analog section is off: the chip was not touched.
    AnalogOff,
    /// The service and component are not in the loaded list.
    UnknownService,
    /// A scan or a calibration has the radio.
    Busy,
};

/// The last value of RadioError: move it when a value is added after it.
constexpr RadioError kLastRadioError = RadioError::Busy;

/// Value of a radio operation, or the reason it failed.
template <typename T>
using RadioResult = std::expected<T, RadioError>;

/// Outcome of a radio command that returns no value. The name ends in
/// Status so that the certifier reads it as a status, not as a query.
using RadioStatus = std::expected<void, RadioError>;

}  // namespace radio
