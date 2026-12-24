// uses-cert: stamp-file GOLD 2DA8-F99F-3B91-022D
/// @file
/// The diag check of the Bluetooth module.
#pragma once

#include "boot/bt_status.hpp"
#include "core/monotonic_clock.hpp"
#include "diag/diag_check.hpp"

namespace composition {

/// The "bt" check, from the published status alone, with no I/O: Passed when
/// the module is ready; Failed, with the name of the failure, when it does
/// not answer or does not take the settings, also during the retries; NotRun
/// otherwise. No speaker is needed. Only once the module is ready, that is
/// reconciled with the DSP, an I2S rate it told that is not the one of the
/// DSP is Failed with "i2s_rate_mismatch"; before that the rate is not
/// judged.
// uses-cert: stamp GOLD 068E-56A5-25FC-382E
class BtCheck final : public diag::IDiagCheck {
public:
    /// Reads the cell and the clock, which must outlive the check.
    BtCheck(const boot::BtStatusCell& status,
            const core::IMonotonicClock& clock) noexcept;

    /// The reading of now.
    [[nodiscard]] diag::Reading read() const override;

private:
    const boot::BtStatusCell& status_;
    const core::IMonotonicClock& clock_;
};

}  // namespace composition
