// uses-cert: stamp-file GOLD B4DE-9A07-8965-94CA
/// @file
/// Waits of the hand-driven transport of U3. This file holds values only.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace storage_shell {

/// Longest a user of the pads waits for another one to finish: a sector
/// erase and its read back take at most about 0.5 s at bit-bang speed.
inline constexpr core::Delay<core::ms> kPadLeaseWait{1000};
/// Longest wait for a page program, with margin over the 3 ms maximum of
/// the accepted parts.
inline constexpr core::Delay<core::ms> kProgramIdleLimit{20};
/// Longest wait for a sector erase, over the 400 ms maximum of the parts.
inline constexpr core::Delay<core::ms> kEraseIdleLimit{1000};
/// Time given away between two status reads.
inline constexpr std::uint32_t kIdlePollMs = 1;
/// Bytes read in one frame before the task beats.
inline constexpr std::size_t kReadChunkBytes = 4096;

}  // namespace storage_shell
