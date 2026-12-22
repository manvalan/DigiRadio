// uses-cert: stamp-file GOLD AFF4-B2FD-DCBA-138D
/// @file
/// Values of the playback memory: stored format, write delay and volume
/// limits.
#pragma once

#include <cstddef>
#include <cstdint>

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

/// Bits of one byte.
constexpr std::size_t kPlaybackByteBits = kByteBits;

/// Quiet time after the last change before the state is written, in ms;
/// it spares the flash.
constexpr std::uint32_t kPlaybackWriteDelayMs = 10000;

/// Wait before a failed step of the restore is tried again, in ms.
constexpr std::uint32_t kResumeRetryMs = 500;

/// Lowest and highest volume, in dB.
constexpr int kVolumeMinDb = -80;
constexpr int kVolumeMaxDb = 0;

/// Highest volume at start-up, in dB: prudente, da confermare con il
/// Direttore C (scala v5).
constexpr int kStartupVolumeMaxDb = -30;

/// Volume of a radio with no stored state, in dB.
constexpr int kDefaultVolumeDb = kStartupVolumeMaxDb;

/// NVS key of the stored playback state.
constexpr char kPlaybackKey[] = "playback";

}  // namespace svc
