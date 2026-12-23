// uses-cert: stamp-file GOLD 99B9-B12C-0225-7B19
/// @file
/// The check of the radio tuner.
#pragma once

#include "core/monotonic_clock.hpp"
#include "diag/diag_check.hpp"
#include "diag_radio/late_radio_health.hpp"

namespace diag {

/// Passes only while the Si4684 runs an application and the last command
/// got a valid reply. With the analog side off it is NotRun.
// uses-cert: stamp GOLD 3CF7-E9E8-67AA-8699
class RadioCheck final : public IDiagCheck {
public:
    /// Reads this health and this clock; both outlive the check.
    RadioCheck(const LateRadioHealth& health,
               const core::IMonotonicClock& clock) noexcept;

    /// The verdict on the last published health, stamped at this read.
    [[nodiscard]] Reading read() const override;

private:
    const LateRadioHealth& health_;
    const core::IMonotonicClock& clock_;
};

}  // namespace diag
