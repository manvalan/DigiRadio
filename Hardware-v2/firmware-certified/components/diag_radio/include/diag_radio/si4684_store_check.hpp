// uses-cert: stamp-file GOLD C1F5-57C1-DC6B-4D8B
/// @file
/// The check of the stored images of the Si4684.
#pragma once

#include "core/monotonic_clock.hpp"
#include "diag/diag_check.hpp"
#include "diag_radio/late_radio_health.hpp"

namespace diag {

/// Passes only when the store is valid and every image is good. It does not
/// need the analog side.
// uses-cert: stamp GOLD 400B-3A26-7D99-BF4A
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
