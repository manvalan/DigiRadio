// uses-cert: stamp-file GOLD CBA4-A53A-83B3-32BD
/// @file
/// Values used only by the tests of the percentages.
#pragma once

#include <cstdint>

namespace core_test {

/// Nothing of the whole.
constexpr std::uint8_t kEmptyShare = 0;

/// The whole.
constexpr std::uint8_t kWholeShare = 100;

/// One over the whole.
constexpr std::uint8_t kBeyondShare = 101;

}  // namespace core_test
