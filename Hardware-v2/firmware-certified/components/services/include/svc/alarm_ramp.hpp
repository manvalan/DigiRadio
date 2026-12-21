// uses-cert: stamp-file GOLD DA44-8CA8-19ED-8B58
/// @file
/// Volume of the wake-up fade-in.
#pragma once

#include <cstdint>

namespace svc {

/// The volume in whole dB after elapsedMs of a fade-in of rampMs: linear
/// from kAlarmRampStartDb to targetDb, never above it, rounded down (the
/// audio controls step in dB). The target at once when rampMs is 0 or the
/// target is not above the start. The caller takes elapsedMs as the
/// unsigned difference of two clock readings, so a wrap does no harm.
[[nodiscard]] int rampDb(int targetDb, std::uint32_t elapsedMs,
                         std::uint32_t rampMs) noexcept;

}  // namespace svc
