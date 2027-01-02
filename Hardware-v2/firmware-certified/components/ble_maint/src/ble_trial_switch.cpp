// uses-cert: stamp-file GOLD DFFA-8E93-1907-7B2B
/// @file
/// The trial BLE switch: the instant first, then the mode.

#include "ble_maint/ble_trial_switch.hpp"

#include "ble_maint/ble_trial_constants.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD CA80-EA3A-392B-4988
void BleTrialSwitch::set(BleTrialMode mode,
                         core::Instant<core::ms> now) noexcept
{
    since_.store(now, std::memory_order_relaxed);
    mode_.store(mode, std::memory_order_release);
}

/// Off is judged at the instant asked, so it ends without any write.
// uses-cert: stamp GOLD E0A1-6102-D32E-7A58
BleTrialMode BleTrialSwitch::mode(core::Instant<core::ms> now) const noexcept
{
    const BleTrialMode mode = mode_.load(std::memory_order_acquire);
    const bool expired =
        now - since_.load(std::memory_order_relaxed) >= kBleTrialOffLimit;
    if (mode == BleTrialMode::Off && expired) {
        return BleTrialMode::Normal;
    }
    return mode;
}

}  // namespace ble_maint
