// uses-cert: stamp-file GOLD 4E92-11FE-F9AB-F9A4
/// @file
/// Values used by the tests of the playback memory.
#pragma once

#include "core/point.hpp"
#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"
#include <cstddef>
#include <cstdint>

namespace svc_test {

/// A volume inside the range and below the start-up limit.
constexpr auto kQuietVolumeDb =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-420});

/// Another volume below the start-up limit.
constexpr auto kOtherVolumeDb =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-500});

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

/// The start of the board.
constexpr core::Instant<core::ms> kBoot{core::Delay<core::ms>{0}};

/// Time of the first change.
constexpr core::Instant<core::ms> kFirstChangeMs{
    core::Delay<core::ms>{1000}};

/// Gap between two changes, shorter than the write delay.
constexpr core::Delay<core::ms> kShortGapMs{3000};

/// The shortest step of the clock.
constexpr core::Delay<core::ms> kOneMs{1};

/// A time just before a 32 bit millisecond counter would wrap.
constexpr core::Instant<core::ms> kNearWrapMs{
    core::Delay<core::ms>{4294967000}};

/// Calls each task makes in the concurrency test.
constexpr std::size_t kConcurrentCalls = 1000;

/// A volume above the start-up limit.
constexpr auto kLoudVolumeDb =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-50});

/// Volumes core accepts and a playback state does not: above 0 dB, and
/// with a fraction of a decibel.
constexpr auto kAboveZeroVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{10});
constexpr auto kFractionalVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-125});

/// One decibel below the quietest volume.
constexpr core::Level<core::ddB> kBelowRangeVolume{-810};

}  // namespace svc_test
