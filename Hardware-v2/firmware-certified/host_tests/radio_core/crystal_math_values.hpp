// uses-cert: stamp-file GOLD 0EEB-5672-3DB5-2AAB
/// @file
/// Values of the tests of the calibration calculations. The frequencies are
/// worked out by hand: new = old - round(old * ppm * 60 / 100 / 1000000).
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio_test {

/// A signal that is good enough.
constexpr std::int8_t kGoodRssi = 45;
constexpr std::int8_t kGoodSnr = 30;

/// Signals just under the thresholds.
constexpr std::int8_t kWeakRssi = 29;
constexpr std::int8_t kWeakSnr = 19;

/// An error and the frequency it leads to from 19199750 Hz.
constexpr std::int32_t kMeasured = 20;
constexpr std::int32_t kCorrected = 19199520;
constexpr std::int32_t kNegativeCorrected = 19199980;

/// The smallest error that changes something.
constexpr std::int32_t kSmallMeasured = 3;
constexpr std::int32_t kSmallCorrected = 19199715;

/// Errors at the bounds of the unchanged band and of plausibility.
constexpr std::int32_t kUnchanged = -2;
constexpr std::int32_t kImplausible = 151;

/// An error that pushes a value near the limit beyond it.
constexpr std::int32_t kNearTopHertz = 19200900;
constexpr std::int32_t kPushesAboveTop = -10;

/// Readings: the trim drops four at each end.
constexpr std::int32_t kBody = -12;
constexpr std::int32_t kOutlier = 200;
constexpr std::size_t kOutliersPerSide = 4;
constexpr std::size_t kTooFewGood = 15;
constexpr std::size_t kEnoughGood = 16;

/// Spread at its largest and just above, around the body.
constexpr std::int32_t kWideSpread = 40;
constexpr std::int32_t kTooWideSpread = 42;

/// Two stations that agree, their mean, and two that do not.
constexpr std::int32_t kFirstStation = 10;
constexpr std::int32_t kSecondStation = 14;
constexpr std::int32_t kStationMean = 12;
constexpr std::int32_t kFarStation = 16;

/// The full scale of the field.
constexpr std::int32_t kFullScale = 254;

/// The lowest value of the field, refused also without the AFC rail flag.
constexpr std::int32_t kBottomScale = -256;

}  // namespace radio_test
