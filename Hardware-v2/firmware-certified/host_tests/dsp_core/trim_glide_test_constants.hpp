// uses-cert: stamp-file GOLD 66A1-5DAD-8DE5-5BC3
/// @file
/// Gains and cells of the trim glide tests.
#pragma once

#include <cstdint>
#include <vector>

namespace dsp::test {

/// Trim cells of the radio in program v5.
constexpr std::uint16_t kRadioTrimLeftCell = 1347;
constexpr std::uint16_t kRadioTrimRightCell = 1346;

/// A course ending between two steps, and the gains written on it.
constexpr double kGlideEndDb = -2.5;
inline const std::vector<double> kGlideCourseDb{-1.0, -2.0, -2.5};

/// A target further away, and one set while the glide is under way.
constexpr double kGlideFarDb = -3.0;
constexpr double kGlideTurnDb = 1.0;
inline const std::vector<double> kGlideBackDb{0.0, 1.0};

/// A start whose steps do not add up to the end exactly.
constexpr double kUnevenStartDb = -23.3;
constexpr double kUnevenEndDb = -22.3;

}  // namespace dsp::test
