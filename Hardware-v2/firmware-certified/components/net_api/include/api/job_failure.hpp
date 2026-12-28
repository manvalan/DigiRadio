// uses-cert: stamp-file GOLD 03A6-181D-AB16-F370
/// @file
/// Why a calibration job route was not served.
#pragma once

#include <cstdint>

#include "boot/http_types.hpp"

namespace api {

/// The failures of the ports of the calibration jobs.
enum class JobFailure : std::uint8_t {
    /// The radio is not there yet.
    Unavailable,
    /// The analog side is off; the job never switches it on.
    AnalogOff,
    /// Another job holds the radio.
    Busy,
    /// The radio task did not answer in time.
    Timeout,
    /// The radio refused the job.
    Rejected,
    /// The body is not one the route reads.
    InvalidBody,
    /// A channel the Band III plan does not have.
    UnknownChannel,
    /// No complete proposal of this boot to apply.
    NotMeasured,
    /// The NVS could not be written.
    StoreFailed
};

/// The answer of the job routes to a failure:
///
///     failure         status  reason
///     Unavailable     503     unavailable
///     AnalogOff       409     analog_off
///     Busy            409     busy
///     Timeout         409     timeout
///     Rejected        409     rejected
///     InvalidBody     400     invalid_json
///     UnknownChannel  400     unknown_channel
///     NotMeasured     409     not_measured
///     StoreFailed     500     store_failed
[[nodiscard]] boot::HttpResponse jobFailureResponse(JobFailure failure);

}  // namespace api
