// uses-cert: stamp-file GOLD ED1C-05D4-4FE8-8685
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

}  // namespace svc
