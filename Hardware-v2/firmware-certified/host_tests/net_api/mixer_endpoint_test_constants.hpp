// uses-cert: stamp-file GOLD 9763-15A7-D70A-9C64
/// @file
/// Values of the tests of the mixer route.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace api_test {

constexpr core::Level<core::ddB> kZeroDeciDb{0};
constexpr core::Level<core::ddB> kLoweredDeciDb{-35};
constexpr core::Level<core::ddB> kSpeakerDeciDb{-300};
/// What "level_db":-3.04 and "level_db":-25 are read as.
constexpr core::Level<core::ddB> kAskedTrimDeciDb{-30};
constexpr core::Level<core::ddB> kAskedVolumeDeciDb{-250};
/// What a level beyond every strip is read as.
constexpr core::Level<core::ddB> kBoundDeciDb{10000};
constexpr std::size_t kAskedChanges = 3;

}  // namespace api_test
