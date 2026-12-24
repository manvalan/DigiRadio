// uses-cert: stamp-file GOLD 5BD0-205E-90BB-7AB3
/// @file
/// Values of the listening: the provisional answers of the product owner
/// live here, one line each. This file holds values only.
#pragma once

#include "core/quantity.hpp"
#include "power/listening_types.hpp"

namespace power {

/// Time on battery with nobody listening before the radio goes to rest.
/// Provisional (accensione-spegnimento-analogico.md, 10.2).
constexpr core::Delay<core::ms> kIdleOffDelay{600000};

/// Time after the power-on in which an unknown speaker counts as
/// listening: it may still be linking again.
constexpr core::Delay<core::ms> kListenGrace{60000};

/// Time between the mute and the cut of the supplies. Longer than the
/// slew of the source mute.
constexpr core::Delay<core::ms> kQuietSettle{200};

/// Provisional: TOSLINK alone does not keep a radio on battery awake.
constexpr ToslinkRule kToslinkCountsOnBattery = ToslinkRule::NotListening;

/// Provisional: the radio comes back after a power cut or an update.
constexpr ResumeRule kResumeAfterRestart = ResumeRule::Resume;

}  // namespace power
