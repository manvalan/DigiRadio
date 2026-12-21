// uses-cert: stamp-file GOLD E40F-AE3A-EA11-6137
/// @file
/// Values of the playback memory: stored format, write delay and volume
/// limits.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"

#include "svc/tune_target_constants.hpp"

namespace svc {

/// Version written as the first byte of the stored playback state. Version 1
/// kept the position of the station in the list and is not read.
constexpr std::uint8_t kPlaybackFormatVersion = 2;

/// Offsets of the fields of the stored state. The last station is a stored
/// tuning target; volume and source are one byte each.
constexpr std::size_t kPlaybackVersionOffset = 0;
constexpr std::size_t kPlaybackHasStationOffset = 1;
constexpr std::size_t kPlaybackTargetOffset = 2;
constexpr std::size_t kPlaybackVolumeOffset =
    kPlaybackTargetOffset + kTuneTargetBytes;
constexpr std::size_t kPlaybackSourceOffset = kPlaybackVolumeOffset + 1;

/// Offset of the CRC-32 (little endian) of all the bytes before it.
constexpr std::size_t kPlaybackChecksumOffset = kPlaybackSourceOffset + 1;

/// Bytes of the CRC-32 field.
constexpr std::size_t kPlaybackChecksumBytes = 4;

/// Bytes of the whole stored state.
constexpr std::size_t kPlaybackStoredBytes =
    kPlaybackChecksumOffset + kPlaybackChecksumBytes;

/// Quiet time after the last change before the state is written; it spares
/// the flash.
constexpr core::Delay<core::ms> kPlaybackWriteDelay{10000};

/// Wait before a failed step of the restore is tried again.
constexpr core::Delay<core::ms> kResumeRetry{500};

/// Lowest and highest volume, in dB.
constexpr int kVolumeMinDb = -80;
constexpr int kVolumeMaxDb = 0;

/// Highest volume at start-up, in dB: prudente, da confermare con il
/// Direttore C (scala v5).
constexpr int kStartupVolumeMaxDb = -30;

/// Highest volume a playback state holds: 0 dB, although core::VolumeLevel
/// reaches further.
constexpr auto kPlaybackMaxVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{0});

/// Ceiling of the volume at start-up, as core knows it.
constexpr auto kStartupVolumeCeiling =
    core::StartupVolume::fixed(core::Level<core::ddB>{-300});

/// The start-up ceiling as a volume.
constexpr auto kStartupVolumeMax =
    core::VolumeLevel::fixed(kStartupVolumeCeiling.value());

/// Volume of a radio with no stored state.
constexpr auto kDefaultVolume = kStartupVolumeMax;

/// Volume of a radio with no stored state, in dB.
constexpr int kDefaultVolumeDb = kStartupVolumeMaxDb;

}  // namespace svc
