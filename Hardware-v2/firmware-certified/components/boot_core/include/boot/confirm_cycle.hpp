// uses-cert: stamp-file GOLD C829-43E3-9045-1BEF
/// @file
/// Cycle that asks the confirm policy about the running image and acts on it.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "boot/analog_on_window.hpp"
#include "boot/analog_view.hpp"
#include "boot/boot_confirm_policy.hpp"
#include "boot/confirm_consent.hpp"
#include "boot/confirm_progress.hpp"
#include "boot/boot_control.hpp"
#include "boot/boot_error.hpp"
#include "boot/health_snapshot.hpp"
#include "boot/health_source.hpp"
#include "boot/self_test_source.hpp"
#include "boot/stability_record.hpp"
#include "core/point.hpp"

namespace boot {

/// The analog evidence, the consent and the stable boot the confirmation
/// waits for.
// uses-cert: stamp GOLD D099-6003-73CA-7EF5
struct ConfirmConditions {
    /// Read-only view of the analog domain.
    const IAnalogView& analog;
    /// Window that counts the continuous analog-on time.
    AnalogOnWindow& window;
    /// Consent of the owner for the running image.
    const IConfirmConsent& consent;
    /// Where the cycle publishes whether the consent may be given.
    ConfirmProgress& progress;
    /// Write that marks the boot as stable.
    StabilityRecord& stability;
};

/// Collaborators of the confirm cycle, passed as one object.
// uses-cert: stamp GOLD 8F46-F65D-C37F-CFF5
struct ConfirmSources {
    /// Source of the health of the board.
    IHealthSource& health;
    /// Source of the self-test checks.
    ISelfTestSource& selfTest;
    /// Control that confirms or rejects the running image.
    IBootControl& control;
    /// Analog window and consent, without which nothing is confirmed.
    ConfirmConditions conditions;
};

/// Decides once per period whether the running image is confirmed or
/// rejected. Once it has confirmed or rejected, it does nothing more: a fault
/// after confirmation is left to the watchdog and to the boot guard.
// uses-cert: stamp GOLD 5E08-E335-E60C-3F0C
class ConfirmCycle {
public:
    /// Binds the cycle to its sources and to the analog-on window.
    ConfirmCycle(ConfirmSources sources,
                 core::Delay<core::s> analogWindow) noexcept;

    /// Reads the analog view, re-runs the self-test checks, then runs one
    /// decision at the given instant. A failed command is returned and retried
    /// on the next step.
    [[nodiscard]] std::expected<void, BootError> step(
        core::Instant<core::ms> now);

private:
    void observeAnalog(core::Instant<core::ms> now);
    void recheckIfDue(core::Instant<core::ms> now);
    [[nodiscard]] ConfirmDecision judge(core::Instant<core::ms> now);
    [[nodiscard]] std::expected<void, BootError> act(ConfirmDecision decision);
    [[nodiscard]] ConfirmEvidence evidenceAt(core::Instant<core::ms> now) const;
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
