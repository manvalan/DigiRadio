// uses-cert: stamp-file GOLD E3FE-B627-8042-837B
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
/// otherwise. No speaker is needed.
// uses-cert: stamp GOLD 1EE6-0D2E-7ED2-BB38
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
