// uses-cert: stamp-file GOLD F436-2C79-E920-C6D1
/// @file
/// Timing of the retries of a network start that failed.
#pragma once

#include "boot/boot_constants.hpp"
#include "core/quantity.hpp"

namespace boot {

/// Wait before the first retry.
constexpr core::Delay<core::ms> kStackRetryFirst{5000};

/// Longest wait between two retries; the wait doubles up to this.
constexpr core::Delay<core::ms> kStackRetryLongest{300000};

/// Longest one attempt may take on the confirm task, checked by measure on
/// the emulator: it must not stretch the confirm period.
constexpr core::Delay<core::ms> kStackRetryBudget{500};

static_assert(kStackRetryBudget < kConfirmPoll,
              "one attempt must fit in a confirm period");

}  // namespace boot
