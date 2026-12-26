// uses-cert: stamp-file GOLD A1A2-3DD6-08D2-3199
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
    BatteryLow,
    /// The measure asked is not taken yet: nothing failed, ask again.
    Warming,
    /// The sound is held and the request would open or raise it: nothing
    /// moved. One value for each reason, answered 409 sound_held.
    HeldStopping,
    HeldSleepFade,
    HeldDspDownload,
    HeldOta,
    HeldRestart,
    HeldStandby
};

}  // namespace api
