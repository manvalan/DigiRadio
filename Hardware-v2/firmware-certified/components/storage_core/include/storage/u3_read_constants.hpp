// uses-cert: stamp-file GOLD 22C0-0B67-97DD-B97A
/// @file
/// Waits and time bound of one read of U3 by hand (safe_mode.cpp,
/// checkExtFlash). This file holds values only.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"
#include "storage/jedec_id_constants.hpp"
#include "storage/u3_recovery_constants.hpp"

namespace storage {

/// Wait with CS high after the status frame.
inline constexpr core::Delay<core::us> kStatusGapWait{5};

/// Waits of half a clock period in one byte: two for each of eight bits.
inline constexpr std::size_t kHalfPeriodsPerByte = 16;

/// Bytes on the wires of one read: opcode and status, opcode and ID.
inline constexpr std::size_t kReadWireBytes = 1 + 1 + 1 + kJedecIdBytes;

/// Sum of every wait of one read of U3, the pad writes not counted.
inline constexpr core::Delay<core::us> kReadWaitTotal =
    kClaimWait + kStatusGapWait +
    kBitBangHalfPeriod * (kReadWireBytes * kHalfPeriodsPerByte);

/// Longest that one read may take (Architect, 23/12).
inline constexpr core::Delay<core::us> kReadTimeLimit{1000};

/// The pad writes get at least half of the limit.
static_assert(kReadWaitTotal * 2 < kReadTimeLimit);

}  // namespace storage
