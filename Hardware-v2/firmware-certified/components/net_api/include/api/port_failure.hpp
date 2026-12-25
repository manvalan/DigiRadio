// uses-cert: stamp-file GOLD 75B3-EF49-A374-657A
/// @file
/// Why a port of the HTTP layer could not serve a call.
#pragma once

namespace api {

/// Failures a port can answer with.
enum class PortFailure {
    /// The device behind the port is absent or not ready.
    Unavailable,
    /// The analog supply is off; the port never switches it on.
    AnalogOff,
    /// The chip has not started.
    NotBooted,
    /// No answer within kPortReplyTimeoutMs.
    Timeout,
    /// The device refused the request.
    Rejected,
    /// What was asked for does not exist.
    NotFound,
    /// The change could not be stored.
    StoreFailed,
    /// Another operation holds the device; the caller may try again.
    Busy,
    /// This release does not offer the operation.
    NotAvailable,
    /// The tuner found no station before its deadline; it stopped there and
    /// is back on the frequency it had.
    TuneFailed,
    /// The battery is too low for what was asked: a cut could leave it half
    /// done.
    BatteryLow
};

}  // namespace api
