// uses-cert: stamp-file GOLD 903B-25EA-017C-225A
/// @file
/// Values the app sends, from the contract of igiRadio
/// (rotte-app-minimo.md, section 5).
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace app_test {

/// master.left_db and right_db at these positions of the slider, 0 to 100:
/// 0, 12, 50 and 100.
constexpr char kSliderMute[] = "-96";
constexpr char kSliderLow[] = "-36";
constexpr char kSliderMiddle[] = "0";
constexpr char kSliderTop[] = "12";

/// The same levels as numbers, in dB.
constexpr double kMuteDb = -96.0;
constexpr double kLowDb = -36.0;
constexpr double kMiddleDb = 0.0;
constexpr double kTopDb = 12.0;

/// The quietest level the radio can save.
constexpr double kQuietestSavedDb = -80.0;

/// Where the resume stops, and where it starts, in dB.
constexpr double kResumeTopDb = -10.0;

/// Rounds of the services loop that pass the whole climb.
constexpr int kRoundsToClimb = 60;

/// The body of the two enhancement routes.
constexpr char kLevelBody[] = R"({"level":50})";

/// Rounds of the services loop that pass the write delay of the state.
constexpr int kRoundsToWrite = 40;

/// Half scale of a meter cell in 8.24: -6.0 dBFS.
constexpr std::int32_t kHalfScaleWord = 1 << 23;

}  // namespace app_test
