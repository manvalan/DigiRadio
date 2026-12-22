// uses-cert: stamp-file GOLD B150-2D5A-1347-4641
/// @file
/// Values used only by the tests of the list of periodic works.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace boot_test {

/// Uptime of the sample tick of the list.
constexpr core::Delay<core::ms> kListTick{100000};

/// Ticks a list of the most works must give.
constexpr std::size_t kFullListTicks = 11;

/// One work more than a list takes.
constexpr std::size_t kOneJobTooMany = 12;

}  // namespace boot_test
