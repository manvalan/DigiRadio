// uses-cert: stamp-file GOLD A95F-F2A6-0462-ACED
/// @file
/// Poles, terms and points of the speaker correction tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace dsp::test {

/// Radii of a pole just inside, on and just outside the unit circle.
constexpr double kRadiusInside = 0.9999;
constexpr double kRadiusOn = 1.0;
constexpr double kRadiusOutside = 1.0001;

/// Closer to the circle than the margin allows.
constexpr double kRadiusWithinMargin = 0.99999999;

/// Steps of 8.24 between a pole and the circle: the closest the margin of an
/// imported stage still refuses, and the next one, which it accepts.
constexpr std::int32_t kStepsWithinMargin = 3;
constexpr std::int32_t kStepsBeyondMargin = 4;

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

/// A peak of +6 dB at 1 kHz, Q 1.41, at 48 kHz, in the text-book form of a
/// room-correction tool (RBJ cookbook, worked out outside this code).
constexpr double kRewB0 = 1.0315779106167673;
constexpr double kRewB1 = -1.9199761435975966;
constexpr double kRewB2 = 0.9049656314387664;
constexpr double kRewA1 = -1.9199761435975966;
constexpr double kRewA2 = 0.9365435420555338;

/// The same band for the designer.
constexpr core::Frequency<core::Hz> kRewCentre{1000};
constexpr double kRewQ = 1.41;
constexpr core::Level<core::ddB> kRewGain{60};

/// How close the two responses must be: the words are rounded.
constexpr double kImportToleranceDb = 0.001;

/// Stages of the speaker output and of each of the other two, as the
/// program has them.
constexpr std::size_t kSpeakerStages = 8;
constexpr std::size_t kLineStages = 4;

/// Stages given to a correction that is not full.
constexpr std::size_t kSomeStages = 2;

}  // namespace dsp::test
