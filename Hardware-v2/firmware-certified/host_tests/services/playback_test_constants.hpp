// uses-cert: stamp-file GOLD 7706-15B0-81D8-3B57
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

/// Time of the first change, in ms.
constexpr std::uint32_t kFirstChangeMs = 1000;

/// Gap between two changes, shorter than the write delay, in ms.
constexpr std::uint32_t kShortGapMs = 3000;

/// A time just before the 32 bit millisecond counter wraps.
constexpr std::uint32_t kNearWrapMs = 4294967000U;

/// A volume above the start-up limit.
constexpr int kLoudVolumeDb = -5;

}  // namespace svc_test
