// uses-cert: stamp-file GOLD C211-8A6A-8672-37F0
/// @file
/// Advertising policy implementation: a closed channel without a password or
/// with a closed window.
#include "ble_maint/advertising_policy.hpp"

#include "ble_maint/ble_constants.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 4A29-E3B9-71FC-0762
AdvertisingMode AdvertisingPolicy::modeFor(PasswordState password,
                                           WindowState window) const
{
    if (password == PasswordState::Absent || window == WindowState::Closed) {
        return AdvertisingMode::Off;
    }
    return AdvertisingMode::Fast;
}

// uses-cert: stamp GOLD C295-5B39-3BAF-E5D2
core::Delay<core::ms> AdvertisingPolicy::interval(AdvertisingMode mode) const
{
    switch (mode) {
    case AdvertisingMode::Fast:
        return kAdvFastInterval;
    case AdvertisingMode::Off:
        break;
    }
    return kAdvOffInterval;
}

}  // namespace ble_maint
