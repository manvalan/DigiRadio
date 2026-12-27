// uses-cert: stamp-file GOLD 8F6B-EEEA-9192-A69E
/// @file
/// Times and sizes of the battery shutdown (ship-mode-batteria.md, 5).
/// This file holds values only.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace power {

/// Bytes of a stored shutdown trace.
inline constexpr std::size_t kShutdownTraceBytes = 8;

/// The largest time since the boot a stored trace can hold, in seconds.
inline constexpr std::uint16_t kTraceSecondsMax = 0xFFFF;

/// Time the board is given to die once the BATFET is off: tSM_DLY is at
/// most 15 s (BQ25896 datasheet, 8.6, p. 13), with a margin.
inline constexpr core::Delay<core::ms> kShipWait{30000};

/// Time the battery must stay critical before the shutdown.
inline constexpr core::Delay<core::ms> kShipAfterCritical{60000};

/// Start of an image on trial during which no shutdown happens, as for
/// the confirmation (PR 266).
inline constexpr core::Delay<core::ms> kShipTrialGate{600000};

/// Time after the immediate try at which a live board counts as refused.
inline constexpr core::Delay<core::ms> kShipRetryWait{5000};

/// Time between the two readings of VBUS_GD that open the shutdown.
inline constexpr core::Delay<core::ms> kShipInputRecheck{1000};

}  // namespace power
