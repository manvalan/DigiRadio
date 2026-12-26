// uses-cert: stamp-file GOLD 48E2-53A6-B4E2-E0B4
/// @file
/// Values of the tests of the mixer commands. Values only: no function
/// lives here.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace dsp::test {

/// A level below unity.
constexpr core::Level<core::ddB> kMixLoweredLevel{-60};

/// A level above unity.
constexpr core::Level<core::ddB> kMixRaisedLevel{30};

/// A boost of one band of a curve of its own.
constexpr core::Level<core::ddB> kMixBandGain{45};

/// A transfer in the middle of a change of scene from the radio one.
constexpr std::size_t kMixFailingTransfer = 40;

/// Coefficients of a correction stage that is stable and not flat.
constexpr double kMixStageB0 = 0.5;

}  // namespace dsp::test
