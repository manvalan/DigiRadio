// uses-cert: stamp-file GOLD 57C5-DD09-EB4E-B6B8
/// @file
/// Lengths of the texts the tests of a shown text tell.
#pragma once

#include <cstddef>

namespace boot_test {

/// Longer than every limit of a shown text.
constexpr std::size_t kLongTold = 60;

/// A short limit, for the cut.
constexpr std::size_t kShortMost = 2;

}  // namespace boot_test
