// uses-cert: stamp-file GOLD 8591-464D-99D0-6146
/// @file
/// Bands, stages and boosts of the curve tests.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace dsp::test {

constexpr core::Frequency<core::Hz> kBandCentre{1000};
constexpr double kBandQ = 1.41;

constexpr std::uint8_t kFirstStage = 0;
constexpr std::uint8_t kMiddleStage = 4;
constexpr std::uint8_t kLastStage = 9;

constexpr core::Level<core::ddB> kFlatGain{0};
constexpr core::Level<core::ddB> kSmallBoost{35};
constexpr core::Level<core::ddB> kBigBoost{80};
constexpr core::Level<core::ddB> kTopBoost{120};
constexpr core::Level<core::ddB> kSomeCut{-60};

}  // namespace dsp::test
