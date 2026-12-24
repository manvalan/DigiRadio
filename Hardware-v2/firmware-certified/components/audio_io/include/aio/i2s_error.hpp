// uses-cert: stamp-file GOLD C522-9E25-8949-55F0
/// @file
/// Errors of the I2S link and the result types that carry them.
#pragma once

#include <cstdint>
#include <expected>

namespace aio {

/// Reasons why a call on the I2S link fails.
enum class I2sError : std::uint8_t {
    /// The board option keeps the ESP32 I2S off.
    Disabled,
    /// The DSP that masters the bus is not running.
    NotReady,
    /// The channel could not be created.
    OpenFailed,
    /// The link is not open.
    NotOpen,
    /// No data moved in time, so the bus clock may be missing.
    Timeout,
    /// The driver or a pin reported a failure.
    IoFailed,
};

/// Value of an I2S call, or the reason it failed.
template <typename T>
using I2sResult = std::expected<T, I2sError>;

/// Outcome of an I2S command that returns no value.
using I2sStatus = std::expected<void, I2sError>;

}  // namespace aio
