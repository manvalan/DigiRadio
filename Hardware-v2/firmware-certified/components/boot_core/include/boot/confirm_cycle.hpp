// uses-cert: stamp-file GOLD BF47-A188-A764-1441
/// @file
/// Cycle that asks the confirm policy about the running image and acts on it.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "boot/boot_confirm_policy.hpp"
#include "boot/boot_control.hpp"
#include "boot/boot_error.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/health_snapshot.hpp"
#include "boot/health_source.hpp"
#include "boot/self_test_source.hpp"
#include "core/point.hpp"

namespace boot {

/// Collaborators of the confirm cycle, passed as one object.
// uses-cert: stamp GOLD 754E-2005-0FBA-B81A
struct ConfirmSources {
    /// Source of the health of the board.
    IHealthSource& health;
    /// Source of the self-test checks.
    ISelfTestSource& selfTest;
    /// Control that confirms or rejects the running image.
    IBootControl& control;
    /// Guard whose counter is cleared once the image is confirmed.
    BootLoopGuard& guard;
};

/// Decides once per period whether the running image is confirmed or
/// rejected. Once it has confirmed or rejected, it does nothing more: a fault
/// after confirmation is left to the watchdog and to the boot guard.
// uses-cert: stamp GOLD 3718-024B-8B39-C046
class ConfirmCycle {
public:
    /// Binds the cycle to its sources and to the stability window.
    ConfirmCycle(ConfirmSources sources,
                 core::Delay<core::ms> stabilityWindow) noexcept;

    /// Re-runs the self-test checks, then runs one decision at the given
    /// instant. A failed command is returned and retried on the next step.
    [[nodiscard]] std::expected<void, BootError> step(
        core::Instant<core::ms> now);

private:
    void recheckIfDue(core::Instant<core::ms> now);
    [[nodiscard]] HealthSnapshot snapshotAt(core::Instant<core::ms> now) const;
    [[nodiscard]] std::expected<void, BootError> confirm();
    [[nodiscard]] std::expected<void, BootError> reject();

    ConfirmSources sources_;
    BootConfirmPolicy policy_;
    bool settled_ = false;
    /// Instant of the last recheck; empty until the first one.
    std::optional<core::Instant<core::ms>> lastRecheck_;
};

}  // namespace boot
