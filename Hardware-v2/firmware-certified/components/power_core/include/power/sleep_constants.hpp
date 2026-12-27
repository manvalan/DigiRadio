// uses-cert: stamp-file GOLD BC04-B01E-9B96-9B1E
/// @file
/// Times of the light sleep asked by the long press (tasto-lungo-sonno.md).
#pragma once

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace power {

/// How long before an alarm the radio wakes, so that the restart, the
/// start of the alarm, a valid time and the download of the DSP fit
/// before it rings. Provisional: it is fixed by a measure (condition 3 of
/// the Architetto); the wake for an alarm is composed off until then.
constexpr core::Delay<core::s> kAlarmWakeLead{60};

/// On the battery the radio wakes this often to read the cell again: the
/// gauge does not alert at the critical charge (agreement with A).
constexpr core::Delay<core::s> kSleepBatteryRecheck{1800};

static_assert(kAlarmWakeLead < kSleepBatteryRecheck,
              "the recheck never comes before the lead of an alarm");

}  // namespace power
