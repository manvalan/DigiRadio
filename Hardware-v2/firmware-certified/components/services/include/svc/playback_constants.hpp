// uses-cert: stamp-file GOLD 90D9-0F4C-278E-CCBB
/// @file
/// Values of the playback memory: stored format, write delay and volume
/// limits.
#pragma once

#include <cstddef>
#include <cstdint>

namespace svc {

/// Version written as the first byte of the stored playback state.
constexpr std::uint8_t kPlaybackFormatVersion = 1;

/// Offsets of the fields of the stored state, one byte each.
constexpr std::size_t kPlaybackVersionOffset = 0;
constexpr std::size_t kPlaybackHasStationOffset = 1;
constexpr std::size_t kPlaybackStationOffset = 2;
constexpr std::size_t kPlaybackVolumeOffset = 3;
constexpr std::size_t kPlaybackSourceOffset = 4;

/// Offset of the CRC-32 (little endian) of all the bytes before it.
constexpr std::size_t kPlaybackChecksumOffset = 5;

/// Bytes of the CRC-32 field.
constexpr std::size_t kPlaybackChecksumBytes = 4;

/// Bytes of the whole stored state.
constexpr std::size_t kPlaybackStoredBytes =
    kPlaybackChecksumOffset + kPlaybackChecksumBytes;

/// Bits of one byte.
constexpr std::size_t kPlaybackByteBits = 8;

/// Quiet time after the last change before the state is written, in ms;
/// it spares the flash.
constexpr std::uint32_t kPlaybackWriteDelayMs = 10000;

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
