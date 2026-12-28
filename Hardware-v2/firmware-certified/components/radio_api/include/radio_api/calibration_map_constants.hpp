// uses-cert: stamp-file GOLD 7440-7D04-D663-7AF0
/// @file
/// The port failure of each calibration error.
#pragma once

#include <array>
#include <utility>

#include "api/calibration_failure.hpp"
#include "radio/xtal_error.hpp"

namespace radio_api {

/// The failures, in the order of XtalError.
constexpr auto kCalibrationFailures =
    std::to_array<api::CalibrationFailure>({
        api::CalibrationFailure::AnalogOff,         // AnalogOff
        api::CalibrationFailure::Listening,         // Listening
        api::CalibrationFailure::BootFailed,        // BootFailed
        api::CalibrationFailure::TuneFailed,        // TuneFailed
        api::CalibrationFailure::WeakSignal,        // WeakSignal
        api::CalibrationFailure::Unstable,          // Unstable
        api::CalibrationFailure::StationsDisagree,  // StationsDisagree
        api::CalibrationFailure::OutOfLimits,       // OutOfLimits
        api::CalibrationFailure::Unavailable,       // SaveFailed
        api::CalibrationFailure::Unavailable,       // Radio
        api::CalibrationFailure::Unavailable,       // Cancelled
    });

static_assert(kCalibrationFailures.size() ==
                  std::to_underlying(radio::XtalError::Cancelled) + 1,
              "every XtalError needs exactly one failure");

}  // namespace radio_api
