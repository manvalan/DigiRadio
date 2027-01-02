// uses-cert: stamp-file GOLD 7756-61E2-D724-9F0F
/// @file
/// The window of the maintenance BLE: whether it is open, why, and the seam
/// through which the service reads it.
#pragma once

#include <cstdint>

#include "ble_maint/advertising_policy.hpp"
#include "ble_maint/session_gate.hpp"
#include "core/point.hpp"

namespace ble_maint {

/// Why the window is as it is.
enum class BleWindowReason : std::uint8_t {
    /// The station has had no address for kBleOpenAfterDown.
    NoAddress,
    /// The address was lost too often lately.
    Unstable,
    /// The boot was less than kBleBootWindow ago.
    AfterBoot,
    /// An app session runs, or ended less than kBleAfterSessionGrace ago.
    Session,
    /// None of the above: the network is stable.
    Stable,
};

/// What the window decides.
// uses-cert: stamp GOLD 1706-D244-3CB2-8244
struct WindowDecision {
    /// Open or closed.
    WindowState state;
    /// Why.
    BleWindowReason why;
};

/// What the window is fed with at each tick of the BLE task.
// uses-cert: stamp GOLD 9467-E3CC-84ED-53A1
struct LinkSample {
    /// Whether the station holds an address.
    LinkState link;
    /// Whether an authenticated session runs.
    SessionState session;
    /// When the sample was taken.
    core::Instant<core::ms> at;
};

/// The window as the service sees it.
// uses-cert: stamp GOLD D0CA-2BF5-EA5C-E775
class IBleWindow {
public:
    /// Lets the concrete window release its resources.
    virtual ~IBleWindow() = default;

    /// Takes a sample of the link and of the session at this instant.
    virtual void sample(core::Instant<core::ms> now) = 0;

    /// What the last sample decided.
    [[nodiscard]] virtual WindowDecision decision() const = 0;
};

}  // namespace ble_maint
