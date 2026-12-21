// uses-cert: stamp-file GOLD FA86-B564-5A79-D2B1
/// @file
/// Values of the playback memory: stored format, write delay and volume
/// limits.
#pragma once

#include <cstddef>
#include <cstdint>

namespace svc {

/// Version written as the first byte of the stored playback state.
constexpr std::uint8_t kPlaybackFormatVersion = 1;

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
