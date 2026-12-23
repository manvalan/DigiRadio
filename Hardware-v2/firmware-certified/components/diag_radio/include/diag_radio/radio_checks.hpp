// uses-cert: stamp-file GOLD E39E-D5F2-A68E-D758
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
// uses-cert: stamp GOLD B4D3-C609-9E5F-39D8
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
