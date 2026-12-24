// uses-cert: stamp-file GOLD 9235-D94B-7091-DC09
/// @file
/// Advertising policy implementation: a closed channel without a password.
#include "ble_maint/advertising_policy.hpp"

#include "ble_maint/ble_constants.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 385D-CCF4-C319-7616
AdvertisingMode AdvertisingPolicy::modeFor(PasswordState password,
                                           LinkState link) const
{
    if (password == PasswordState::Absent) {
        return AdvertisingMode::Off;
    }
    if (link == LinkState::Up) {
        return AdvertisingMode::Slow;
    }
    return AdvertisingMode::Fast;
}

// uses-cert: stamp GOLD AEC5-2062-3F5F-021C
core::Delay<core::ms> AdvertisingPolicy::interval(AdvertisingMode mode) const
{
    switch (mode) {
    case AdvertisingMode::Slow:
        return kAdvSlowInterval;
    case AdvertisingMode::Fast:
        return kAdvFastInterval;
    case AdvertisingMode::Off:
        break;
    }
    return kAdvOffInterval;
}

}  // namespace ble_maint
