// uses-cert: stamp-file GOLD 4087-9853-5E58-77F6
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

/// A source byte past the last source.
constexpr std::uint8_t kUnknownSourceByte = 4;

/// A station flag that is neither absent nor present.
constexpr std::uint8_t kBadStationFlag = 2;

/// A volume byte below the range: -100 dB as a signed byte.
constexpr std::uint8_t kTooLowVolumeByte = 156;

}  // namespace svc_test
