// uses-cert: stamp-file GOLD 29E3-F9B9-1937-623B
/// @file
/// The check of the radio tuner.
#pragma once

#include "core/monotonic_clock.hpp"
#include "diag/diag_check.hpp"
#include "diag_radio/late_radio_health.hpp"

namespace diag {

/// Passes only while the Si4684 runs an application and the last command
/// got a valid reply. With the analog side off it is NotRun.
// uses-cert: stamp GOLD 9D03-85B2-9A83-0321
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
