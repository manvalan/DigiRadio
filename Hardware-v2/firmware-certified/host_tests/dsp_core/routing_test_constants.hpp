// uses-cert: stamp-file GOLD 57ED-51E6-DF3A-9651
/// @file
/// Gains and words of the routing tests.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace dsp::test {

constexpr core::Ratio<core::percent> kShareNone{0};
constexpr core::Ratio<core::percent> kShareHalf{50};
constexpr core::Ratio<core::percent> kShareWhole{100};
constexpr core::Ratio<core::percent> kShareBelow{-1};
constexpr core::Ratio<core::percent> kShareAbove{101};

constexpr std::int32_t kWordNone = 0x00000000;
constexpr std::int32_t kWordHalf = 0x00800000;
constexpr std::int32_t kWordWhole = 0x01000000;

}  // namespace dsp::test
