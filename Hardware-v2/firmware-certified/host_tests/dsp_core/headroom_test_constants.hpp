// uses-cert: stamp-file GOLD 455D-3CAE-A248-45F0
/// @file
/// Boosts, counts and headrooms of the headroom tests, in tenths of a dB.
#pragma once

#include "core/quantity.hpp"

namespace dsp::test {

constexpr core::Level<core::ddB> kNoBoost{0};
constexpr core::Level<core::ddB> kBoostFree{60};
constexpr core::Level<core::ddB> kBoostJustOver{61};
constexpr core::Level<core::ddB> kBoostStrong{90};
constexpr core::Level<core::ddB> kBoostHighest{120};
constexpr core::Level<core::ddB> kBoostTooLow{-1};
constexpr core::Level<core::ddB> kBoostTooHigh{121};

constexpr core::Level<core::ddB> kRoomNone{0};
constexpr core::Level<core::ddB> kRoomJustOver{-1};
constexpr core::Level<core::ddB> kRoomOneCause{-30};
constexpr core::Level<core::ddB> kRoomTwoCauses{-60};
constexpr core::Level<core::ddB> kRoomTwoAndStrong{-90};
constexpr core::Level<core::ddB> kRoomMost{-120};

}  // namespace dsp::test
