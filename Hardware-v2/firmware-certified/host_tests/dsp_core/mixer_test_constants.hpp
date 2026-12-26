// uses-cert: stamp-file GOLD 9B25-E8D3-6B6C-6951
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

constexpr core::Level<core::ddB> kNewTrim{-30};
constexpr core::Level<core::ddB> kLowerTrim{-50};
constexpr core::Level<core::ddB> kNewSpeakerLevel{-255};
constexpr core::Level<core::ddB> kTrimTooLoud{125};
constexpr core::Level<core::ddB> kTrimTooSoft{-245};
constexpr core::Level<core::ddB> kSpeakerTooLoud{125};

constexpr double kNewTrimDb = -3.0;
constexpr double kNewSpeakerDb = -25.5;

}  // namespace dsp::test
