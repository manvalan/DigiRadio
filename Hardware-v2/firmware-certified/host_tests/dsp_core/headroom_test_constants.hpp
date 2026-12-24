// uses-cert: stamp-file GOLD 2426-8AD6-C2E6-DEAE
/// @file
/// Boosts, counts and headrooms of the headroom tests, in tenths of a dB.
#pragma once

#include "core/quantity.hpp"

namespace dsp::test {

constexpr core::Level<core::ddB> kNoBoost{0};
constexpr core::Level<core::ddB> kBoostFree{60};
constexpr core::Level<core::ddB> kBoostJustOver{61};
constexpr core::Level<core::ddB> kBoostSixAndHalf{65};
constexpr core::Level<core::ddB> kBoostStrong{90};
constexpr core::Level<core::ddB> kBoostHighest{120};
constexpr core::Level<core::ddB> kBoostTooLow{-1};
constexpr core::Level<core::ddB> kBoostTooHigh{121};

constexpr core::Level<core::ddB> kRoomNone{0};
constexpr core::Level<core::ddB> kRoomJustOver{-31};
constexpr core::Level<core::ddB> kRoomSixAndHalf{-35};
constexpr core::Level<core::ddB> kRoomOneCause{-30};
constexpr core::Level<core::ddB> kRoomTwoCauses{-60};
constexpr core::Level<core::ddB> kRoomThreeCauses{-90};
constexpr core::Level<core::ddB> kRoomMost{-120};

}  // namespace dsp::test
