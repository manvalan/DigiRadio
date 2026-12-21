// uses-cert: stamp-file GOLD 498A-C363-17DA-C327
/// @file
/// Limits of the saved stations and of the preset keys.
#pragma once

#include <cstddef>
#include <cstdint>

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
inline constexpr std::size_t kStationBlobWordBytes = 4;
inline constexpr std::size_t kStationBlobByteBits = 8;

}  // namespace svc
