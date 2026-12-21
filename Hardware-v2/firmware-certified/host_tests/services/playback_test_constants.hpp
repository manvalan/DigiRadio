// uses-cert: stamp-file GOLD 6A08-6C16-9B39-C26B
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

/// A format version that does not exist.
constexpr std::uint8_t kUnknownVersion = 99;

}  // namespace svc_test
