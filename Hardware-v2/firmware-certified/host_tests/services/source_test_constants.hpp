// uses-cert: stamp-file GOLD E7FF-A34E-26EB-30FD
/// @file
/// Values used by the tests of the source selection.
#pragma once

#include <cstdint>

namespace svc_test {

/// A chosen volume above the start-up ceiling and one below it, in dB.
constexpr int kLoudVolumeDb = -10;
constexpr int kSoftVolumeDb = -50;

/// Changes each thread asks for in the concurrency tests.
constexpr int kConcurrentSelects = 1000;

}  // namespace svc_test
