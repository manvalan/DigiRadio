// uses-cert: stamp-file GOLD FB5A-3593-6272-4850
/// @file
/// Bring-up command and waits of U3. This file holds values only.
#pragma once

#include <array>
#include <cstdint>

#include "storage/jedec_id.hpp"

namespace storage {

/// Release from Deep Power-Down: wakes a part that an earlier run, or the
/// safe firmware, left asleep. It writes nothing.
inline constexpr std::uint8_t kOpReleasePowerDown = 0xAB;

/// Wait after the release. tRES1 of the accepted parts was not found by the
/// research (FS12) and is in the microseconds; 20 ms is two ticks at HZ
/// 100, so at least one whole tick passes.
inline constexpr std::uint32_t kReleaseWaitMs = 20;

/// The parts that may hold the filesystem.
inline constexpr std::array kU3Parts{FlashPart::Gd25q128,
                                     FlashPart::W25q128jv};

}  // namespace storage
