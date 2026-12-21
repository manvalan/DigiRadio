// uses-cert: stamp-file GOLD AFE0-82B8-6156-188C
/// @file
/// Limits of the saved stations and of the preset keys.
#pragma once

#include <cstddef>
#include <cstdint>

#include "svc/tune_target_constants.hpp"

namespace svc {

/// Most stations the radio keeps.
inline constexpr std::size_t kMaxStations = 20;

inline constexpr int kMinPresetSlot = 1;
inline constexpr int kMaxPresetSlot = 20;

/// Longest station name, in bytes of its UTF-8 text.
inline constexpr std::size_t kMaxStationNameBytes = 32;

/// FM band II and the tuning raster.
inline constexpr std::uint32_t kFmMinKhz = 87500;
inline constexpr std::uint32_t kFmMaxKhz = 108000;
inline constexpr std::uint32_t kFmStepKhz = 50;

/// Last index of the DAB band III frequency table; the first is 0.
inline constexpr std::uint8_t kDabMaxFreqIndex = 37;

/// Version written as the first byte of the stored station list.
inline constexpr std::uint8_t kStationBlobVersion = 1;

/// Header of the stored list: version and number of records.
inline constexpr std::size_t kStationBlobVersionOffset = 0;
inline constexpr std::size_t kStationBlobCountOffset = 1;
inline constexpr std::size_t kStationBlobHeaderBytes = 2;

/// Bytes of a 32-bit field (little endian) and bits of one byte.
inline constexpr std::size_t kStationBlobWordBytes = kWordBytes;
inline constexpr std::size_t kStationBlobByteBits = kByteBits;

/// Offsets inside one record. It starts with the stored tuning target; each
/// optional field has a flag before it; the name is padded with zeros to its
/// longest length.
inline constexpr std::size_t kStationBandOffset = kTargetBandOffset;
inline constexpr std::size_t kStationTargetOffset = kTargetValueOffset;
inline constexpr std::size_t kStationHasSidOffset = kTargetHasSidOffset;
inline constexpr std::size_t kStationSidOffset = kTargetSidOffset;
inline constexpr std::size_t kStationHasCidOffset = kTargetHasCidOffset;
inline constexpr std::size_t kStationCidOffset = kTargetCidOffset;
inline constexpr std::size_t kStationHasSlotOffset = 15;
inline constexpr std::size_t kStationSlotOffset = 16;
inline constexpr std::size_t kStationNameLengthOffset = 17;
inline constexpr std::size_t kStationNameOffset = 18;
inline constexpr std::size_t kStationRecordBytes =
    kStationNameOffset + kMaxStationNameBytes;

/// Longest station blob: header, a full list and the CRC word at the end.
inline constexpr std::size_t kStationBlobMaxBytes =
    kStationBlobHeaderBytes + kMaxStations * kStationRecordBytes +
    kStationBlobWordBytes;

/// Text the caller sends to confirm the reset of an unreadable list.
inline constexpr char kStationsResetConfirmation[] = "erase-stations";

/// Key of the stored station list.
inline constexpr char kStationsKey[] = "stations";

}  // namespace svc
