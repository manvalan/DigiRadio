// uses-cert: stamp-file GOLD 0CB1-3272-F3E9-7A32
/// @file
/// The check of the stored images of the Si4684.
#pragma once

#include "core/monotonic_clock.hpp"
#include "diag/diag_check.hpp"
#include "diag_radio/late_radio_health.hpp"

namespace diag {

/// Passes only when the store is valid and every image is good. It does not
/// need the analog side.
// uses-cert: stamp GOLD 9372-1E25-DDA8-C053
class Si4684StoreCheck final : public IDiagCheck {
public:
    /// Reads this health and this clock; both outlive the check.
    Si4684StoreCheck(const LateRadioHealth& health,
                     const core::IMonotonicClock& clock) noexcept;

    /// The verdict on the inspected store, stamped at this read.
    [[nodiscard]] Reading read() const override;

private:
    const LateRadioHealth& health_;
    const core::IMonotonicClock& clock_;
};

}  // namespace diag
