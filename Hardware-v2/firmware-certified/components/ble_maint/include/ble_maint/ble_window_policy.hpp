// uses-cert: stamp-file GOLD E018-7989-29B6-D43E
/// @file
/// When the window of the maintenance BLE opens and closes.
#pragma once

#include <cstdint>
#include <optional>

#include "ble_maint/ble_window.hpp"
#include "ble_maint/link_stability.hpp"
#include "core/point.hpp"

namespace ble_maint {

/// Opens the window while an app session runs, while the station has had no
/// address for kBleOpenAfterDown, while the network is unstable, in the
/// kBleBootWindow after the boot and for kBleAfterSessionGrace after a session.
/// An open window closes only once none of these holds and the address has
/// been there for kBleCloseAfterStable: a short bounce neither opens a closed
/// window nor closes an open one.
///
/// When several reasons hold at once, the one shown is the first of: a
/// running session, no address, an unstable network, the boot window, the
/// grace after a session. The state is open in every case; the order only
/// says why, from the reason that lasts longest or matters most for access.
// uses-cert: stamp GOLD 4B4D-FC97-447C-83E0
class BleWindowPolicy {
public:
    /// Counts the boot window from `bootAt`.
    explicit BleWindowPolicy(core::Instant<core::ms> bootAt) noexcept;

    /// Takes the sample and decides again.
    void observe(const LinkSample& sample);

    /// What the last sample decided; closed before the first one.
    [[nodiscard]] WindowDecision decision() const noexcept;

    /// How many times the window opened since the boot.
    [[nodiscard]] std::uint32_t cycles() const noexcept;

private:
    void noteSession(SessionState session, core::Instant<core::ms> at);
    [[nodiscard]] WindowDecision decide(core::Instant<core::ms> now) const;
    [[nodiscard]] std::optional<BleWindowReason> reasonToOpen(
        core::Instant<core::ms> now) const;
    [[nodiscard]] std::optional<BleWindowReason> networkReason(
        core::Instant<core::ms> now) const;
    [[nodiscard]] bool inGrace(core::Instant<core::ms> now) const;

    core::Instant<core::ms> bootAt_;
    LinkStability stability_;
    SessionState session_ = SessionState::None;
    std::optional<core::Instant<core::ms>> sessionEnd_;
    WindowDecision decision_{WindowState::Closed, BleWindowReason::Stable};
    std::uint32_t cycles_ = 0;
};

}  // namespace ble_maint
