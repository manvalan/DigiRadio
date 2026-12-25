// uses-cert: stamp-file GOLD 14E3-FEFD-9CE1-F3B4
/// @file
/// Values of the tests of the ports of the v6 sound.
#pragma once

#include "core/quantity.hpp"

namespace dsp_ports::test {

/// The volume the speaker shows before a request, and one it is asked.
constexpr core::Level<core::ddB> kShownVolume{-200};
constexpr core::Level<core::ddB> kAskedVolume{-260};
/// A level asked of an input.
constexpr core::Level<core::ddB> kAskedInput{-90};
/// A delay asked of the optical output.
constexpr int kAskedDelayMs = 40;
/// The first number of a stage that halves the signal.
constexpr double kHalving = 0.5;

}  // namespace dsp_ports::test
