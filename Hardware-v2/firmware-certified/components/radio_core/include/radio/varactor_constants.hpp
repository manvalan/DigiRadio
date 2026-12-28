// uses-cert: stamp-file GOLD 424F-F45C-F649-E2D6
/// @file
/// The NVS record of the DAB varactor line, laid out as the crystal one.
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio {

/// Version of the record.
constexpr std::uint8_t kVaractorRecordVersion = 1;

/// Places of the fields: version, VARM and VARB (low byte first) and the
/// CRC-32 of those five bytes (low byte first).
constexpr std::size_t kVaractorVersionAt = 0;
constexpr std::size_t kVaractorSlopeAt = 1;
constexpr std::size_t kVaractorInterceptAt = 3;
constexpr std::size_t kVaractorCrcAt = 5;

/// Bytes of the record.
constexpr std::size_t kVaractorRecordBytes = 9;

}  // namespace radio
