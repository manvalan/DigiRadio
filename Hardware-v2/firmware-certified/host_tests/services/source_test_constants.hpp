// uses-cert: stamp-file GOLD 9A80-5EF3-27BE-4F27
/// @file
/// Values used by the tests of the source selection.
#pragma once

#include <cstdint>

namespace svc_test {

/// A chosen volume above the start-up ceiling and one below it, in dB.
constexpr int kLoudVolumeDb = -10;
constexpr int kSoftVolumeDb = -50;

/// Count of power-ons just before it wraps around to zero.
constexpr std::uint32_t kLastPowerCycle = 0xFFFFFFFF;

/// Changes each thread asks for in the concurrency tests.
constexpr int kConcurrentSelects = 1000;

}  // namespace svc_test
