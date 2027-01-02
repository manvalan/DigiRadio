// uses-cert: stamp-file GOLD D737-A22A-7721-6FF7
/// @file
/// The switch of the maintenance BLE of the trial image, kept in RAM.
#pragma once

#include <atomic>

#include "ble_maint/ble_trial_mode.hpp"
#include "core/point.hpp"
#include "core/quantity.hpp"

namespace ble_maint {

/// The mode the route sets and the BLE task reads. It starts Normal at every
/// boot. Off lasts kBleTrialOffLimit from its setting, then reads Normal;
/// On lasts until it is changed. Both members are atomic: the route writes
/// the instant before the mode, so a reader that sees Off sees its instant.
// uses-cert: stamp GOLD 64E7-E7D8-E155-6258
class BleTrialSwitch final {
public:
    /// Normal, as after a boot.
    BleTrialSwitch() noexcept = default;

    /// Sets the mode at the given instant.
    void set(BleTrialMode mode, core::Instant<core::ms> now) noexcept;

    /// The mode in force at the given instant.
    [[nodiscard]] BleTrialMode mode(
        core::Instant<core::ms> now) const noexcept;

private:
    std::atomic<BleTrialMode> mode_{BleTrialMode::Normal};
    std::atomic<core::Instant<core::ms>> since_{
        core::Instant<core::ms>{core::Delay<core::ms>{0}}};
};

}  // namespace ble_maint
