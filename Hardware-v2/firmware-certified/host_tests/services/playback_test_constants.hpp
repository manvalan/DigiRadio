// uses-cert: stamp-file GOLD D4A1-DDF1-B00B-388D
/// @file
/// Values used by the tests of the playback memory.
#pragma once

#include <cstdint>

namespace svc_test {

/// A volume inside the range and below the start-up limit.
constexpr int kQuietVolumeDb = -42;

/// Another volume below the start-up limit.
constexpr int kOtherVolumeDb = -50;

/// A station index.
constexpr std::uint8_t kStationIndex = 7;

}  // namespace svc_test
