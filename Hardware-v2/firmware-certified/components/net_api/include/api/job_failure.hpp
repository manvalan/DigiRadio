// uses-cert: stamp-file GOLD 33B1-1F79-6471-8BB9
/// @file
/// Why a calibration job route was not served.
#pragma once

#include <cstdint>

#include "api/api_error.hpp"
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
    StoreFailed,
    /// A member the body must have is not there.
    MissingField,
    /// A member of the body is of another type or out of its range.
    InvalidValue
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
///     MissingField    400     missing_field
///     InvalidValue    400     invalid_input
[[nodiscard]] boot::HttpResponse jobFailureResponse(JobFailure failure);

/// The failure of a body the codec refused: InvalidBody for text that is
/// not JSON or too large, MissingField for a member that is not there,
/// InvalidValue for any other (Verifica 1 on PR 368).
[[nodiscard]] JobFailure bodyFailureOf(ApiError error) noexcept;

}  // namespace api
