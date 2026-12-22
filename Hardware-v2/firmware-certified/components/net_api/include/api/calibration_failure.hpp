// uses-cert: stamp-file GOLD EAC4-9A23-C4AD-6018
/// @file
/// Why a crystal calibration was not done.
#pragma once

#include <cstdint>

#include "boot/http_types.hpp"

namespace api {

/// The failures of the calibration port.
enum class CalibrationFailure : std::uint8_t {
    Unavailable,
    AnalogOff,
    Busy,
    Timeout,
    Rejected,
    Listening,
    WeakSignal,
    Unstable,
    StationsDisagree,
    OutOfLimits,
    BootFailed,
    TuneFailed,
    NotMeasured
};

/// The answer of the calibration routes to a failure.
[[nodiscard]] boot::HttpResponse calibrationFailureResponse(
    CalibrationFailure failure);

}  // namespace api
