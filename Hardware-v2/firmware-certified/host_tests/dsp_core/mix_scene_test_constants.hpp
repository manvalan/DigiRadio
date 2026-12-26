// uses-cert: stamp-file GOLD 2CB4-BF00-6EAD-6103
/// @file
/// Levels and counts of the v6 scene tests, in tenths of a dB for levels.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace dsp::test {

constexpr core::Level<core::ddB> kGainClosed{-800};
constexpr core::Level<core::ddB> kGainJustOpen{-799};
constexpr core::Level<core::ddB> kGainHighest{120};
constexpr core::Level<core::ddB> kGainUnity{0};
constexpr core::Level<core::ddB> kGainTooSoft{-801};
constexpr core::Level<core::ddB> kGainTooLoud{121};
constexpr core::Level<core::ddB> kGainOther{-125};

constexpr core::Level<core::ddB> kHeadroomLowest{-120};
constexpr core::Level<core::ddB> kHeadroomTooLow{-121};
constexpr core::Level<core::ddB> kHeadroomTooHigh{1};

constexpr std::uint8_t kFirstUserSlot = 1;
constexpr std::uint8_t kLastUserSlot = 8;
constexpr std::uint8_t kSlotBelow = 0;
constexpr std::uint8_t kSlotAbove = 9;

constexpr std::size_t kNoOpenInput = 0;
constexpr std::size_t kOneOpenInput = 1;
constexpr std::size_t kTwoOpenInputs = 2;
constexpr std::size_t kThreeOpenInputs = 3;

}  // namespace dsp::test
