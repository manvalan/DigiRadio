// uses-cert: stamp-file GOLD 2E54-3C72-52A6-753D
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
    /// The action is not allowed while an OTA is in progress.
    OtaInProgress,
    /// A device answered, but it is not the one the driver expects.
    WrongDevice,
    /// The device did not enable writing, so nothing was written.
    WriteProtected,
    /// The charger was not identified at start-up, so no battery may be
    /// declared until the next one.
    ChargerNotIdentified,
    /// The battery is critical and there is no input, so the analog domain
    /// stays off.
    BatteryCritical,
    /// The board is about to reboot, so nothing new starts.
    RestartPending,
    /// The board has no gauge, so no battery may be declared on it.
    GaugeAbsent,
    /// The command is refused for the channel or source it comes from.
    /// It must stay the last enumerator: tables are sized on it.
    Denied,
};

/// Value of a driver call, or the reason it failed.
template <typename T>
using PlatformResult = std::expected<T, PlatformError>;

/// Outcome of a driver command that returns no value. The name ends in
/// Status so that the certifier reads it as a status, not as a query.
using PlatformStatus = std::expected<void, PlatformError>;

}  // namespace platform
