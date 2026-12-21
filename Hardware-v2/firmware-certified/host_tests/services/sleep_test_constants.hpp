// uses-cert: stamp-file GOLD 73D6-A942-806D-D05A
/// @file
/// Values used by the tests of the sleep timer.
#pragma once

#include <cstdint>

namespace svc_test {

/// Time of the start, in ms.
constexpr std::uint32_t kStartMs = 1000;

/// One more than the longest sleep, in minutes.
constexpr std::uint32_t kTooManyMinutes = 121;

/// The longest sleep, in minutes.
constexpr std::uint32_t kLongestMinutes = 120;

}  // namespace svc_test
