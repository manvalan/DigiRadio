// uses-cert: stamp-file GOLD 0A42-14C8-F266-43D8
/// @file
/// Sample rate and limits of the parametric EQ. Values only: no function
/// lives here.
#pragma once

#include <cstddef>

namespace dsp {

/// Sample rate of the DSP program.
constexpr double kEqSampleRateHz = 48000.0;

/// Lowest centre frequency of a band.
constexpr double kEqMinHz = 20.0;

/// Highest centre frequency of a band.
constexpr double kEqMaxHz = 20000.0;

/// Lowest quality factor of a band.
constexpr double kEqMinQ = 0.1;

/// Highest quality factor of a band.
constexpr double kEqMaxQ = 10.0;

/// Deepest cut of a band.
constexpr double kEqMinGainDb = -12.0;

/// Highest boost of a band.
constexpr double kEqMaxGainDb = 12.0;

/// Divisor of the cookbook's peaking amplitude: A = 10^(dB / divisor).
constexpr double kEqPeakingDbDivisor = 40.0;

/// Stage that holds the fixed 20 Hz high-pass and cannot be changed.
constexpr std::size_t kEqLockedStage = 0;

/// First stage the app's audio profile can change.
constexpr std::size_t kEqFirstProfileStage = 1;

/// Stages the app's audio profile can change, from the first one.
constexpr std::size_t kEqProfileStages = 5;

}  // namespace dsp
