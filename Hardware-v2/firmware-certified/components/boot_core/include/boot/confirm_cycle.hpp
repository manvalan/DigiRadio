// uses-cert: stamp-file GOLD 1235-D660-F996-C048
/// @file
/// Cycle that asks the confirm policy about the running image and acts on it.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/boot_confirm_policy.hpp"
#include "boot/boot_control.hpp"
#include "boot/boot_error.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/health_snapshot.hpp"
#include "boot/health_source.hpp"
#include "boot/self_test_source.hpp"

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
// uses-cert: stamp GOLD 1652-A4CE-7767-1C7D
class ConfirmCycle {
public:
    /// Binds the cycle to its sources and to the stability window.
    ConfirmCycle(ConfirmSources sources,
                 std::uint32_t stabilityWindowMs) noexcept;

    /// Re-runs the self-test checks, then runs one decision at the given
    /// uptime. A failed command is returned and retried on the next step.
    [[nodiscard]] std::expected<void, BootError> step(std::uint32_t nowMs);

private:
    [[nodiscard]] HealthSnapshot snapshotAt(std::uint32_t nowMs) const;
    [[nodiscard]] std::expected<void, BootError> confirm();
    [[nodiscard]] std::expected<void, BootError> reject();

    ConfirmSources sources_;
    BootConfirmPolicy policy_;
    bool settled_ = false;
};

}  // namespace boot
