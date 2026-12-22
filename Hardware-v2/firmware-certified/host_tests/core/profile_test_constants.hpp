// uses-cert: stamp-file GOLD BDBA-C4FB-BEB9-7EDF
/// @file
/// Values used by the tests of the sound profile.
#pragma once

#include <cstdint>
#include <limits>

#include "core/quantity.hpp"

namespace core_test {

/// Band centres at and past the two ends.
constexpr core::Frequency<core::Hz> kBelowLowestHz{19};
constexpr core::Frequency<core::Hz> kLowestHz{20};
constexpr core::Frequency<core::Hz> kHighestHz{20000};
constexpr core::Frequency<core::Hz> kAboveHighestHz{20001};

/// A band centre in the middle.
constexpr core::Frequency<core::Hz> kMiddleHz{1000};

/// Quality factors at and past the two ends.
constexpr double kBelowLowestQ = 0.09;
constexpr double kLowestQ = 0.10;
constexpr double kHighestQ = 10.0;
constexpr double kAboveHighestQ = 10.01;

/// A quality factor and the hundredths it rounds to.
constexpr double kFineQ = 1.414;
constexpr core::Ratio<core::percent> kFineQHundredths{141};

/// Values no quality factor can be.
constexpr double kNotANumber = std::numeric_limits<double>::quiet_NaN();
constexpr double kInfinite = std::numeric_limits<double>::infinity();

/// Band gains at and past the two ends.
constexpr core::Level<core::ddB> kTopGain{120};
constexpr core::Level<core::ddB> kBottomGain{-120};
constexpr core::Level<core::ddB> kTooHighGain{121};
constexpr core::Level<core::ddB> kTooLowGain{-121};

/// A band gain that changes the sound, and none.
constexpr core::Level<core::ddB> kCutGain{-35};
constexpr core::Level<core::ddB> kNoGain{0};

/// Source levels at and past the two ends.
constexpr core::Level<core::ddB> kTopTrim{120};
constexpr core::Level<core::ddB> kBottomTrim{-240};
constexpr core::Level<core::ddB> kTooHighTrim{121};
constexpr core::Level<core::ddB> kTooLowTrim{-241};

/// A source level other than zero.
constexpr core::Level<core::ddB> kSoftTrim{-60};

/// Bass intensities.
constexpr core::Ratio<core::percent> kTopBass{200};
constexpr core::Ratio<core::percent> kTooMuchBass{201};
constexpr core::Ratio<core::percent> kFullBass{100};

/// Stages of the equalizer.
constexpr std::uint8_t kLockedStageNumber = 0;
constexpr std::uint8_t kFreeStageNumber = 3;
constexpr std::uint8_t kLastStageNumber = 9;
constexpr std::uint8_t kNoStageNumber = 10;

}  // namespace core_test
