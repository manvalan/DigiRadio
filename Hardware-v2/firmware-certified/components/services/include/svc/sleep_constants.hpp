// uses-cert: stamp-file GOLD 5217-258E-53EE-449A
/// @file
/// Values of the sleep timer.
#pragma once

#include <cstdint>

namespace svc {

/// Shortest and longest sleep, in minutes.
constexpr std::uint32_t kMinSleepMinutes = 1;
constexpr std::uint32_t kMaxSleepMinutes = 120;

/// Milliseconds in one minute.
constexpr std::uint32_t kMsPerSleepMinute = 60000;

/// Length of the fade out at the end of the sleep, in ms.
constexpr std::uint32_t kSleepFadeOutMs = 30000;

/// Attenuation the fade out goes down to, in dB, from 0.
constexpr int kSleepFadeOutFloorDb = -45;

}  // namespace svc
