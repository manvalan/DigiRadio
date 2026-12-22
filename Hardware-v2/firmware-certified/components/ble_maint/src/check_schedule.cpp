// uses-cert: stamp-file GOLD 28D5-ED1D-7D30-7001
/// @file
/// Times of the checks of the maintenance service.

#include "ble_maint/check_schedule.hpp"

#include <algorithm>

#include "ble_maint/ble_constants.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 1C61-07D2-9734-A47E
bool CheckSchedule::isDue(boot::BleStatus state,
                          core::Instant<core::ms> now) const noexcept
{
    if (state == boot::BleStatus::NotStarted) {
        return true;
    }
    const auto wait = state == boot::BleStatus::TransportFailed ? retryWait_
                                                                : kBleRecheck;
    return now - lastCheck_ >= wait;
}

// uses-cert: stamp GOLD 8DDC-BD60-2D3C-DC95
void CheckSchedule::checked(core::Instant<core::ms> now) noexcept
{
    lastCheck_ = now;
}

// uses-cert: stamp GOLD 6590-B3E2-B1D2-2747
void CheckSchedule::stackFailed(core::Instant<core::ms> now) noexcept
{
    lastCheck_ = now;
    retryWait_ = retryWait_ == core::Delay<core::ms>{0}
                     ? kBleRetryBaseWait
                     : std::min(retryWait_ * 2, kBleRetryMaxWait);
}

// uses-cert: stamp GOLD F892-D21F-E12E-2DE1
void CheckSchedule::stackUp() noexcept
{
    retryWait_ = core::Delay<core::ms>{0};
}

}  // namespace ble_maint
