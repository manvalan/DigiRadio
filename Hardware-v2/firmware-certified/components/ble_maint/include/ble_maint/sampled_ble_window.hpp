// uses-cert: stamp-file GOLD 9DE5-489D-5526-0E92
/// @file
/// The window of the maintenance BLE fed by the station and the session gate.
#pragma once

#include "ble_maint/ble_window.hpp"
#include "ble_maint/ble_window_cell.hpp"
#include "ble_maint/ble_window_policy.hpp"
#include "ble_maint/session_gate.hpp"
#include "boot/wifi.hpp"
#include "core/point.hpp"

namespace ble_maint {

/// What the window reads and where it publishes; all must outlive it.
// uses-cert: stamp GOLD 736D-5438-1221-B4B6
struct BleWindowSources {
    /// The station: an address or not.
    const boot::IWifi& station;
    /// The gate: an authenticated session or not.
    const SessionGate& gate;
    /// Where the window is published for the health card.
    BleWindowCell& cell;
};

/// Samples the station and the gate on the BLE task, feeds the policy and
/// publishes what it decides.
// uses-cert: stamp GOLD 57DA-0729-B6F0-2E31
class SampledBleWindow final : public IBleWindow {
public:
    /// Reads the sources; the boot window is counted from `bootAt`.
    SampledBleWindow(const BleWindowSources& sources,
                     core::Instant<core::ms> bootAt) noexcept;

    /// Takes a sample of the station and of the gate, and publishes.
    void sample(core::Instant<core::ms> now) override;

    /// What the last sample decided.
    [[nodiscard]] WindowDecision decision() const override;

private:
    BleWindowSources sources_;
    BleWindowPolicy policy_;
};

}  // namespace ble_maint
