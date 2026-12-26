// uses-cert: stamp-file GOLD AA67-7E54-0D9B-F000
/// @file
/// Boosts, counts and headrooms of the headroom tests, in tenths of a dB.
#pragma once

#include "core/quantity.hpp"

namespace dsp::test {

constexpr core::Level<core::ddB> kNoBoost{0};
constexpr core::Level<core::ddB> kBoostFree{30};
constexpr core::Level<core::ddB> kBoostJustOver{31};
constexpr core::Level<core::ddB> kBoostSix{60};
constexpr core::Level<core::ddB> kBoostEightAndFifth{82};
constexpr core::Level<core::ddB> kBoostStrong{90};
constexpr core::Level<core::ddB> kBoostHighest{120};
constexpr core::Level<core::ddB> kBoostTooLow{-1};
constexpr core::Level<core::ddB> kBoostTooHigh{121};

constexpr core::Level<core::ddB> kRoomNone{0};
constexpr core::Level<core::ddB> kRoomJustOver{-1};
constexpr core::Level<core::ddB> kRoomEightAndFifth{-52};
constexpr core::Level<core::ddB> kRoomPop{-31};
constexpr core::Level<core::ddB> kRoomBass{-24};
constexpr core::Level<core::ddB> kRoomLive{-19};
constexpr core::Level<core::ddB> kRoomOneCause{-30};
constexpr core::Level<core::ddB> kRoomTwoCauses{-60};
constexpr core::Level<core::ddB> kRoomThreeCauses{-90};
constexpr core::Level<core::ddB> kRoomMost{-120};

}  // namespace dsp::test
