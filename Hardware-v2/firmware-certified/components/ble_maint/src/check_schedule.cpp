// uses-cert: stamp-file GOLD 4B98-96E0-77D8-1C9D
/// @file
/// Times of the checks of the maintenance service.

#include "ble_maint/check_schedule.hpp"

#include <algorithm>

#include "ble_maint/ble_constants.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 2604-D57C-D930-D437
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

// uses-cert: stamp GOLD 6736-ADE9-7495-70C8
void CheckSchedule::checked(core::Instant<core::ms> now) noexcept
{
    lastCheck_ = now;
}

// uses-cert: stamp GOLD C442-B3F9-8D21-6B7E
void CheckSchedule::stackFailed(core::Instant<core::ms> now) noexcept
{
    lastCheck_ = now;
    retryWait_ = retryWait_ == core::Delay<core::ms>{0}
                     ? kBleRetryBaseWait
                     : std::min(retryWait_ * 2, kBleRetryMaxWait);
}

// uses-cert: stamp GOLD 5F93-E8F5-49B7-EF55
void CheckSchedule::stackUp() noexcept
{
    retryWait_ = core::Delay<core::ms>{0};
}

}  // namespace ble_maint
