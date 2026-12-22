// uses-cert: stamp-file GOLD B13B-C7CC-6311-1F7C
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
    /// The device is taken by a long operation.
    Busy
};

}  // namespace api
