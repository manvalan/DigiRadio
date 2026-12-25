// uses-cert: stamp-file GOLD 3117-59DA-D9B2-2285
/// @file
/// Poles, terms and points of the speaker correction tests.
#pragma once

#include <array>
#include <cstddef>

namespace dsp::test {

/// Radii of a pole just inside, on and just outside the unit circle.
constexpr double kRadiusInside = 0.9999;
constexpr double kRadiusOn = 1.0;
constexpr double kRadiusOutside = 1.0001;

/// Closer to the circle than the margin allows.
constexpr double kRadiusWithinMargin = 0.99999999;

/// Angle of the complex pairs, in radians.
constexpr double kPoleAngle = 0.7;

/// A harmless real pole to go with the one under test.
constexpr double kOtherPole = 0.5;

/// A term that does not fit in 8.24.
constexpr double kTooLargeTerm = 128.0;

/// Five terms that all differ, to tell the slots apart.
constexpr double kDistinctB0 = 0.875;
constexpr double kDistinctB1 = 0.25;
constexpr double kDistinctB2 = 0.125;
constexpr double kDistinctA1 = 0.5;
constexpr double kDistinctA2 = -0.0625;

/// A stage nothing like the pass-through.
constexpr double kHalfGain = 0.5;

}  // namespace dsp::test
