// uses-cert: stamp-file GOLD 49AA-52AD-C11D-F0A6
/// @file
/// Values used by the tests of the playback memory.
#pragma once

#include "core/point.hpp"
#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"
#include <array>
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

/// Rounds of the restore, many more than it takes to give up.
constexpr int kManyRounds = 40;

/// Rounds of the restore, more than the Busy answers it waits through
/// (svc::kResumeBusyAttempts).
constexpr int kRoundsPastTheScanWait = 300;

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

/// A volume below the range: -100 dB in tenths, as two stored bytes.
constexpr std::uint8_t kTooLowVolumeLowByte = 0x18;
constexpr std::uint8_t kTooLowVolumeHighByte = 0xFC;

/// A volume one tenth above the range: +12,1 dB.
constexpr std::uint8_t kTooLoudVolumeLowByte = 0x79;
constexpr core::Level<core::ddB> kAboveRangeVolume{121};

/// -12,5 dB and its stored bytes.
constexpr auto kTenthsVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-125});
constexpr std::uint8_t kTenthsLowByte = 0x83;
constexpr std::uint8_t kTenthsHighByte = 0xFF;

/// Bytes of a stored state of format 3.
constexpr std::size_t kThirdFormatBytes = 24;

/// A state of format 2 as a radio wrote it: FM 101500 kHz, -40 dB, DAB.
constexpr std::array<std::uint8_t, 23> kSecondFormatState{
    0x02, 0x01, 0x00, 0x7C, 0x8C, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0xD8, 0x01, 0x06, 0xDE, 0x31, 0x91};

/// The volume of kSecondFormatState.
constexpr auto kSecondFormatVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-400});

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

/// The loudest volume and a volume above 0 dB.
constexpr auto kLoudestVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{120});
constexpr auto kAboveZeroVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{10});

/// One decibel below the quietest volume.
constexpr core::Level<core::ddB> kBelowRangeVolume{-810};

}  // namespace svc_test
