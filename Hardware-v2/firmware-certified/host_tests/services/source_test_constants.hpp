// uses-cert: stamp-file GOLD CEBA-3790-A0C0-C56B
/// @file
/// Values used by the tests of the source selection.
#pragma once

#include <cstdint>

namespace svc_test {

/// Count of power-ons just before it wraps around to zero.
constexpr std::uint32_t kLastPowerCycle = 0xFFFFFFFF;

}  // namespace svc_test
