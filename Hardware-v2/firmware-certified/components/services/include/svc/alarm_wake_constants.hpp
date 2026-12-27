// uses-cert: stamp-file GOLD 7C42-112B-0723-0479
/// @file
/// Times of the wake sequence of an alarm.
#pragma once

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace svc {

/// Longest wait for the analog supply to be on after it was asked.
inline constexpr core::Delay<core::ms> kAlarmSupplyWait{10000};

/// Longest wait, once the supply is on, for the DSP program to run with the
/// audio read. PROVISIONAL until the emulator measures a download
/// (condition 5 of the sequence): the program is about 84 KB, about 0,3 s at
/// the 2,5 MHz of dsp::kAdauSpiClock, plus the reset and lock waits of the
/// bring-up, so this leaves a wide margin.
inline constexpr core::Delay<core::ms> kAlarmDspWait{10000};

/// Longest wait for a tuner that is not ready before the beep rings.
inline constexpr core::Delay<core::ms> kAlarmTuneWait{30000};

/// Longest a whole wake, or a whole closing, goes on asking. The three
/// partial waits of a wake (supply, DSP, tuner) fit under it together, so
/// that each of them can run out and tell its own outcome.
inline constexpr core::Delay<core::ms> kAlarmWakeBudget{60000};
static_assert(kAlarmSupplyWait + kAlarmDspWait + kAlarmTuneWait
              < kAlarmWakeBudget);

/// Longest a beep rings when the alarm has no duration.
inline constexpr core::Delay<core::ms> kAlarmBeepMaxDuration{600000};

}  // namespace svc
