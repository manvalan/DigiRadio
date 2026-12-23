// uses-cert: stamp-file GOLD A606-9732-B3FD-7170
/// @file
/// Values the app sends, from the contract of igiRadio
/// (rotte-app-minimo.md, section 5).
#pragma once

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

/// The bodies of the two enhancement routes, and one above their range.
constexpr char kStereoBody[] = R"({"level":40})";
constexpr char kBassBody[] = R"({"level":70})";
constexpr char kLevelOverBody[] = R"({"level":101})";

/// What GET shows once both are set.
constexpr char kShownLevels[] = R"("stereo_level":40,"bass_level":70)";

/// Rounds of the services loop that pass the write delay of the state.
constexpr int kRoundsToWrite = 40;

}  // namespace app_test
