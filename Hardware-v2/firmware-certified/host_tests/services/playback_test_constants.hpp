// uses-cert: stamp-file GOLD A4E7-3207-90EA-264D
/// @file
/// Values used by the tests of the playback memory.
#pragma once

#include "core/quantity.hpp"
#include <cstddef>
#include <cstdint>

namespace svc_test {

/// A volume inside the range and below the start-up limit.
constexpr int kQuietVolumeDb = -42;

/// Another volume below the start-up limit.
constexpr int kOtherVolumeDb = -50;

/// The FM frequency of the last station, in kHz.
constexpr core::Frequency<core::kHz> kStationKhz{101500};

/// A frequency in kHz that is not on the FM raster.
constexpr core::Frequency<core::kHz> kBadStationKhz{101533};

/// A format version that was stored by no radio: the first one, which kept
/// the position of the station in the list.
constexpr std::uint8_t kFirstFormatVersion = 1;

/// Bytes of a stored state of the first format version.
constexpr std::size_t kFirstFormatBytes = 9;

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

/// Calls each task makes in the concurrency test.
constexpr std::size_t kConcurrentCalls = 1000;

/// A volume above the start-up limit.
constexpr int kLoudVolumeDb = -5;

}  // namespace svc_test
