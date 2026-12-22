// uses-cert: stamp-file GOLD 40CF-2823-B425-533F
/// @file
/// Decision to confirm, wait for or reject the image that is running.
#pragma once

#include <cstdint>

#include "boot/health_snapshot.hpp"
#include "core/quantity.hpp"
#include "boot/self_test_report.hpp"

namespace boot {

/// What the boot path does with the running image.
enum class ConfirmDecision { Wait, Confirm, Reject };

/// Confirms a boot only after the stability window, with every check
/// passed. A fault rejects at once and is never waited out.
// uses-cert: stamp GOLD 5272-34A9-8F1B-986D
class BootConfirmPolicy {
public:
    /// Sets the uptime after which a healthy boot may be confirmed. A window
    /// shorter than the approved minimum is raised to that minimum.
    explicit BootConfirmPolicy(core::Delay<core::ms> stabilityWindow) noexcept;

    /// Decides what to do with the image, given the health and self-test.
    [[nodiscard]] ConfirmDecision evaluate(
        const HealthSnapshot& health,
        const SelfTestReport& report) const noexcept;

private:
    [[nodiscard]] bool isMature(const HealthSnapshot& health) const noexcept;

    core::Delay<core::ms> stabilityWindow_;
};

}  // namespace boot
