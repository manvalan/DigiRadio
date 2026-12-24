// uses-cert: stamp-file GOLD 4927-7530-7EE6-D75B
/// @file
/// Times of the shutdown on a critical battery (batteria/02-analisi-piano.md,
/// 2.f, and the conditions of the Architetto). Values only.
#pragma once

#include "core/quantity.hpp"

namespace power {

/// Time a critical battery must last, with the gate open, before the ship
/// mode: after the 30 s of kBatteryHold that made it critical.
constexpr core::Delay<core::ms> kShutdownGrace{60000};

/// Time from the start during which an image still in trial never shuts
/// the board down: a wrong reading at start must not switch off a radio
/// that was just updated.
constexpr core::Delay<core::ms> kTrialShutdownGuard{600000};

/// Sleep of the ESP32 once the ship mode is armed: longer than tSM_DLY
/// (10 to 15 s, p.8), so the BATFET opens first; when an adapter came in
/// meanwhile the board wakes and starts again.
constexpr core::Delay<core::s> kShipSettleSleep{60};

/// Sleep of the ESP32 when the ship mode could not be written: on waking
/// the start finds the battery again and tries once more.
constexpr core::Delay<core::s> kShutdownRetrySleep{3600};

}  // namespace power
