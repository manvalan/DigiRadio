// uses-cert: stamp-file GOLD 0646-8017-C3C6-581B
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
    TuneFailed
};

}  // namespace api
