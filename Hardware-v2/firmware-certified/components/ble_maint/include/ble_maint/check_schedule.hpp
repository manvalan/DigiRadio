// uses-cert: stamp-file GOLD FB20-C37D-4FDB-DDEC
/// @file
/// When the maintenance service looks again at the record and the stack.
#pragma once

#include "boot/ble_status.hpp"
#include "core/point.hpp"
#include "core/quantity.hpp"

namespace ble_maint {

/// Times the checks of the service. A closed or running BLE is checked every
/// kBleRecheck. A stack that failed is tried again after kBleRetryBaseWait,
/// then twice as long after each further failure, up to kBleRetryMaxWait.
// uses-cert: stamp GOLD 8643-D722-B247-1B4F
class CheckSchedule {
public:
    /// Whether a check is due now, for a service in the given state.
    [[nodiscard]] bool isDue(boot::BleStatus state,
                             core::Instant<core::ms> now) const noexcept;

    /// Records that a check ran now.
    void checked(core::Instant<core::ms> now) noexcept;

    /// Records that the stack failed now: the next attempt waits longer.
    void stackFailed(core::Instant<core::ms> now) noexcept;

    /// Records that the stack advertises: a later failure waits the first
    /// wait again.
    void stackUp() noexcept;

private:
    core::Instant<core::ms> lastCheck_{core::Delay<core::ms>{0}};
    core::Delay<core::ms> retryWait_{0};
};

}  // namespace ble_maint
