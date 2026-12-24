// uses-cert: stamp-file GOLD C280-668C-CBA9-B20C
/// @file
/// The radio checks and the health they read, built together.
#pragma once

#include "core/monotonic_clock.hpp"
#include "diag_radio/late_radio_health.hpp"
#include "diag_radio/radio_check.hpp"
#include "diag_radio/si4684_store_check.hpp"

namespace diag {

/// Exists with the board, before the radio: the start binds the health once
/// it builds the radio.
// uses-cert: stamp GOLD 6D01-D2B0-624A-2306
struct RadioChecks {
    /// Builds both checks over the health; the clock outlives them.
    explicit RadioChecks(const core::IMonotonicClock& clock) noexcept;

    /// The health of the radio, bound by the start.
    LateRadioHealth health;
    /// The check of the tuner.
    RadioCheck radio;
    /// The check of the stored images.
    Si4684StoreCheck store;
};

}  // namespace diag
