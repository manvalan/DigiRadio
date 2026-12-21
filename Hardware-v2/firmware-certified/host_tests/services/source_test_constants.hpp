// uses-cert: stamp-file GOLD F02D-505B-0533-4E5F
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

}  // namespace svc_test
