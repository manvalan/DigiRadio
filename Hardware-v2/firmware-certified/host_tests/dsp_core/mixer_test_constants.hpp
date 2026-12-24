// uses-cert: stamp-file GOLD E51A-CAF1-4D22-5CCC
/// @file
/// Levels of the mixer tests, in tenths of a dB unless said otherwise.
#pragma once

#include "core/quantity.hpp"

namespace dsp::test {

constexpr core::Level<core::ddB> kRadioTrim{-35};
constexpr core::Level<core::ddB> kBluetoothTrim{20};
constexpr core::Level<core::ddB> kEsp32Trim{-60};
constexpr core::Level<core::ddB> kSpeakerLevel{-300};
constexpr core::Level<core::ddB> kLineLevel{0};
constexpr core::Level<core::ddB> kLineOffLevel{-10};

}  // namespace dsp::test
