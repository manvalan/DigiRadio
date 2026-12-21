// uses-cert: stamp-file GOLD 8FE5-0B52-3D56-2CF8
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

/// A sleep of two minutes, its length in ms and where its fade out starts.
constexpr std::uint32_t kTwoMinutesMs = 120000;
constexpr std::uint32_t kFadeStartsAtMs = 90000;

/// A start 50 s before the millisecond clock wraps.
constexpr std::uint32_t kNearWrapMs = 4294917295;

/// Half way through the fade out, and its last millisecond.
constexpr std::uint32_t kHalfFadeAtMs = 105000;
constexpr std::uint32_t kLastSleepMs = 119999;

/// The attenuation half way through the fade out and at its end, in dB.
constexpr int kHalfFadeDb = -22;
constexpr int kLastFadeDb = -44;

}  // namespace svc_test
