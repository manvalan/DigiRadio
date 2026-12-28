// uses-cert: stamp-file GOLD 6EA3-7271-4B0F-4427
/// @file
/// The error of the crystal job view for each calibration error.
#pragma once

#include <array>
#include <utility>

#include "api/crystal_job_views.hpp"
#include "radio/xtal_error.hpp"

namespace radio_api {

/// The errors of the view, in the order of XtalError.
constexpr auto kCrystalJobErrors = std::to_array<api::CrystalJobError>({
    api::CrystalJobError::Radio,             // AnalogOff
    api::CrystalJobError::Radio,             // Listening
    api::CrystalJobError::BootFailed,        // BootFailed
    api::CrystalJobError::TuneFailed,        // TuneFailed
    api::CrystalJobError::WeakSignal,        // WeakSignal
    api::CrystalJobError::Unstable,          // Unstable
    api::CrystalJobError::StationsDisagree,  // StationsDisagree
    api::CrystalJobError::OutOfLimits,       // OutOfLimits
    api::CrystalJobError::Radio,             // SaveFailed
    api::CrystalJobError::Radio,             // Radio
    api::CrystalJobError::Cancelled,         // Cancelled
});

static_assert(kCrystalJobErrors.size() ==
                  std::to_underlying(radio::XtalError::Cancelled) + 1,
              "every XtalError needs exactly one error of the view");

}  // namespace radio_api
