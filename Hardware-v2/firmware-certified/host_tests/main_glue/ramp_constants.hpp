// uses-cert: stamp-file GOLD 23BD-01EB-0431-4398
/// @file
/// Values of the tests of the resume ramp.
#pragma once

#include "main_glue/main_glue_constants.hpp"

namespace glue_test {

/// Saved volumes: below the resume ceiling and far above it, in dB.
constexpr double kModerateDb = -15.0;
constexpr double kVeryLoudDb = 6.0;
constexpr double kMuteDb = -96.0;

/// The same, the start-up and resume ceilings and the step, in tenths.
constexpr int kModerateTenths = -150;
constexpr int kVeryLoudTenths = 60;
constexpr int kStartTenths = -300;
constexpr int kResumeTenths = -100;
constexpr int kStepTenths = 10;

/// Rounds in the middle of a climb, and many more than a whole one.
constexpr int kRoundsHalfway = 6;
constexpr int kRampRounds = 60;

}  // namespace glue_test
