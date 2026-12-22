// uses-cert: stamp-file GOLD C4A7-C169-C8BA-7A95
/// @file
/// Values of the sound profiles: stored format and times.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/profile_ranges.hpp"
#include "core/quantity.hpp"
#include "svc/profiled_source.hpp"

namespace svc {

/// Version written as the first byte of the stored profiles.
constexpr std::uint8_t kProfileBlobVersion = 1;

/// Bytes of the version.
constexpr std::size_t kProfileHeaderBytes = 1;

/// Bytes of one stage: kind, frequency, quality and gain.
constexpr std::size_t kStageRecordBytes = 7;

/// Offsets inside a stage.
constexpr std::size_t kStageKindOffset = 0;
constexpr std::size_t kStageFrequencyOffset = 1;
constexpr std::size_t kStageQualityOffset = 3;
constexpr std::size_t kStageGainOffset = 5;

/// Kinds of a stored stage.
constexpr std::uint8_t kFactoryStageKind = 0;
constexpr std::uint8_t kBandStageKind = 1;

/// Offsets inside a record, after the stages.
constexpr std::size_t kRecordLevelOffset =
    core::kEqStageCount * kStageRecordBytes;
constexpr std::size_t kRecordLoudnessOffset = kRecordLevelOffset + 2;
constexpr std::size_t kRecordBassModeOffset = kRecordLoudnessOffset + 1;
constexpr std::size_t kRecordBassIntensityOffset = kRecordBassModeOffset + 1;

/// Bytes of the record of one source.
constexpr std::size_t kProfileRecordBytes = kRecordBassIntensityOffset + 1;

/// Bytes of the CRC-32 (little endian) of all the bytes before it.
constexpr std::size_t kProfileCrcBytes = 4;

/// Bytes of the whole stored profiles.
constexpr std::size_t kProfileBlobBytes =
    kProfileHeaderBytes + kProfiledSources.size() * kProfileRecordBytes +
    kProfileCrcBytes;

/// Quiet time after the last change before the profiles are written; it
/// spares the flash.
constexpr core::Delay<core::ms> kProfileWriteDelay{10000};

/// Wait before profiles that could not be read are read again.
constexpr core::Delay<core::ms> kProfileReloadDelay{1000};

}  // namespace svc
