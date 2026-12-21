// uses-cert: stamp-file GOLD 9C13-8B65-8031-58DA
/// @file
/// Values of the store state and command size tests.
#pragma once

#include <cstddef>

namespace radio_test {

/// Bytes of the longest command: POWER_UP.
constexpr std::size_t kLongestCommandBytes = 16;

/// Scratch buffer of the store checks: smaller than the images, so that they
/// are read in several pieces.
constexpr std::size_t kInspectScratch = 64;

}  // namespace radio_test
