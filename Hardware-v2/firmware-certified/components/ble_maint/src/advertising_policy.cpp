// uses-cert: stamp-file GOLD E179-D69E-522A-0228
/// @file
/// Advertising policy implementation: a closed channel without a password.
#include "ble_maint/advertising_policy.hpp"

#include <cstdint>

#include "ble_maint/ble_constants.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 6430-6A26-7EBF-49F2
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

// uses-cert: stamp GOLD A4C0-145E-787D-E00A
std::uint32_t AdvertisingPolicy::intervalMs(AdvertisingMode mode) const
{
    switch (mode) {
    case AdvertisingMode::Slow:
        return kAdvSlowIntervalMs;
    case AdvertisingMode::Fast:
        return kAdvFastIntervalMs;
    case AdvertisingMode::Off:
        break;
    }
    return kAdvOffIntervalMs;
}

}  // namespace ble_maint
