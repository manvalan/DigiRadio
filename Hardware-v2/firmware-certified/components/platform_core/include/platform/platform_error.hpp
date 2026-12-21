// uses-cert: stamp-file GOLD 49BB-D49C-1858-8C5C
/// @file
/// Errors that the board drivers report, and the result type they return.
#pragma once

#include <cstdint>
#include <expected>

namespace platform {

/// Reasons why a driver call on the board fails.
enum class PlatformError : std::uint8_t {
    /// The device did not answer in time.
    Timeout,
    /// The device refused the transfer.
    Nack,
    /// The device or the bus is in use by another transfer.
    Busy,
    /// The caller passed a value the driver cannot use.
    BadArgument,
    /// The device has no power, so it cannot answer.
    NotPowered,
    /// The underlying driver reported a failure of its own.
    Driver,
    /// A device answered, but it is not the one the driver expects.
    WrongDevice,
};

/// Value of a driver call, or the reason it failed.
template <typename T>
using PlatformResult = std::expected<T, PlatformError>;

/// Outcome of a driver command that returns no value. The name ends in
/// Status so that the certifier reads it as a status, not as a query.
using PlatformStatus = std::expected<void, PlatformError>;

}  // namespace platform
