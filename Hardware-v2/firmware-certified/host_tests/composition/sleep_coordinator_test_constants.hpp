// uses-cert: stamp-file GOLD 5BDB-3C4A-2B28-8F24
/// @file
/// Times of the tests of the sleep coordinator.
#pragma once

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace sleep_test {

/// The period of the services loop in these tests.
inline constexpr core::Delay<core::ms> kLoopStep{100};

/// A millisecond, the step just before a limit.
inline constexpr core::Delay<core::ms> kOneMs{1};

}  // namespace sleep_test
