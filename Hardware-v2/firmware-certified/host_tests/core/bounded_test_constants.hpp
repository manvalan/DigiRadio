// uses-cert: stamp-file GOLD 3CAE-312D-D21F-B1A8
/// @file
/// Values used only by the tests of the bounded values.
#pragma once

#include <cstdint>

namespace core_test {

/// The slowest speed of a serial line.
constexpr std::int32_t kSlowestBaud = 1200;

/// The fastest speed of a serial line.
constexpr std::int32_t kFastestBaud = 3000000;

/// A common speed.
constexpr std::int32_t kUsualBaud = 115200;

/// One under the slowest speed.
constexpr std::int32_t kTooSlowBaud = 1199;

/// One over the fastest speed.
constexpr std::int32_t kTooFastBaud = 3000001;

/// Empty, in percent.
constexpr std::int32_t kNonePercent = 0;

/// Full, in percent.
constexpr std::int32_t kFullPercent = 100;

/// One under empty.
constexpr std::int32_t kUnderPercent = -1;

/// One over full.
constexpr std::int32_t kOverPercent = 101;

}  // namespace core_test
