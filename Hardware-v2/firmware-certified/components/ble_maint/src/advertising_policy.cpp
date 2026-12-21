// uses-cert: stamp-file GOLD F752-4E67-527B-C7C5
/// @file
/// Advertising policy implementation: a closed channel without a password.
#include "ble_maint/advertising_policy.hpp"

#include "ble_maint/ble_constants.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD F075-2DA6-42A8-1A85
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

// uses-cert: stamp GOLD 4AB1-3328-DA12-93D7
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
