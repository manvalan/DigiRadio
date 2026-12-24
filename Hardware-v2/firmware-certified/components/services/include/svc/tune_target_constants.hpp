// uses-cert: stamp-file GOLD 45FD-9961-B21E-F96B
/// @file
/// Byte layout of a stored tuning target and of its 32-bit fields.
#pragma once

#include <cstddef>

namespace svc {

/// Bytes of a 32-bit field (little endian) and bits of one byte.
inline constexpr std::size_t kWordBytes = 4;
inline constexpr std::size_t kByteBits = 8;

/// Offsets inside a stored target: the band, the FM frequency in kHz or the
/// DAB table index, then each optional DAB field with a flag before it.
inline constexpr std::size_t kTargetBandOffset = 0;
inline constexpr std::size_t kTargetValueOffset = 1;
inline constexpr std::size_t kTargetHasSidOffset = 5;
inline constexpr std::size_t kTargetSidOffset = 6;
inline constexpr std::size_t kTargetHasCidOffset = 10;
inline constexpr std::size_t kTargetCidOffset = 11;

/// Bytes of the whole stored target.
inline constexpr std::size_t kTuneTargetBytes = 15;

}  // namespace svc
