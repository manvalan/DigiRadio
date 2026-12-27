// uses-cert: stamp-file GOLD 7C33-9F47-CBD2-DAC3
/// @file
/// Values of the playback memory: stored format, write delay and volume
/// limits.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"

#include "svc/resume_ceiling.hpp"
#include "svc/tune_target_constants.hpp"

namespace svc {

/// Version written as the first byte of the stored playback state: the volume
/// is in tenths of a decibel. Version 1 kept the position of the station in
/// the list and is not read.
constexpr std::uint8_t kPlaybackFormatVersion = 3;

/// The version before it, with the volume in whole decibels in one byte. It
/// is read and never written.
constexpr std::uint8_t kPlaybackSecondFormatVersion = 2;

/// Offsets of the fields of the stored state. The last station is a stored
/// tuning target; the volume is two bytes (see stored_volume.hpp) and the
/// source one.
constexpr std::size_t kPlaybackVersionOffset = 0;
constexpr std::size_t kPlaybackHasStationOffset = 1;
constexpr std::size_t kPlaybackTargetOffset = 2;
constexpr std::size_t kPlaybackVolumeOffset =
    kPlaybackTargetOffset + kTuneTargetBytes;
constexpr std::size_t kPlaybackSourceOffset = kPlaybackVolumeOffset + 2;

/// Offset of the CRC-32 (little endian) of all the bytes before it.
constexpr std::size_t kPlaybackChecksumOffset = kPlaybackSourceOffset + 1;

/// Bytes of the CRC-32 field.
constexpr std::size_t kPlaybackChecksumBytes = 4;

/// Bytes of the whole stored state.
constexpr std::size_t kPlaybackStoredBytes =
    kPlaybackChecksumOffset + kPlaybackChecksumBytes;

/// Bytes of the whole state of the second version: one volume byte less.
constexpr std::size_t kPlaybackSecondStoredBytes = kPlaybackStoredBytes - 1;

/// Quiet time after the last change before the state is written; it spares
/// the flash.
constexpr core::Delay<core::ms> kPlaybackWriteDelay{10000};

/// Wait before a failed step of the restore is tried again.
constexpr core::Delay<core::ms> kResumeRetry{500};

/// Refused or unanswered tunes of the last station after which the restore
/// gives it up until the next power-on. With kResumeRetry between them a DAB
/// ensemble has at least five seconds to list its services.
constexpr std::uint8_t kResumeTuneAttempts = 10;

/// Busy answers of the tuner, one each kResumeRetry or more, after which
/// the restore gives the station up until the next power-on: a scan holds
/// the radio for less (static_assert in services_constants.hpp of main).
constexpr std::uint16_t kResumeBusyAttempts = 240;

/// Ceiling of the volume at start-up, as core knows it.
constexpr auto kStartupVolumeCeiling =
    core::StartupVolume::fixed(core::Level<core::ddB>{-300});

/// The start-up ceiling as a volume.
constexpr auto kStartupVolumeMax =
    core::VolumeLevel::fixed(kStartupVolumeCeiling.value());

/// Ceiling of the volume the resume climbs back to; to be confirmed by ear.
constexpr auto kResumeCeiling =
    ResumeCeiling::fixed(core::Level<core::ddB>{-100});

/// The resume ceiling as a volume.
constexpr auto kResumeVolumeMax =
    core::VolumeLevel::fixed(kResumeCeiling.value());

/// Rise of the climb at each round of the services loop.
constexpr core::Level<core::ddB> kResumeRampStep{10};

/// Volume of a radio with no stored state.
constexpr auto kDefaultVolume = kStartupVolumeMax;


}  // namespace svc
