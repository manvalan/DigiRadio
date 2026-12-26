// uses-cert: stamp-file GOLD 30C0-92D5-D29F-F6BC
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
#include "boot/reject_restart.hpp"
#include "boot/safe_switch.hpp"
#include "boot/self_test_source.hpp"
#include "boot/site_consent_hook.hpp"
#include "boot/stability_record.hpp"
#include "core/point.hpp"

namespace boot {

/// The analog evidence, the consent and the stable boot the confirmation
/// waits for.
// uses-cert: stamp GOLD DAB4-2471-C036-F90A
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
    /// Consent from the release site, asked after each decision.
    SiteConsentHook& site;
    /// Silence before a rejection, and the one restart of a trial image
    /// whose rejection failed.
    RejectRestart& rejectRestart;
};

/// Collaborators of the confirm cycle, passed as one object.
// uses-cert: stamp GOLD CA3C-56ED-4F6B-7173
struct ConfirmSources {
    /// Source of the health of the board.
    IHealthSource& health;
    /// Source of the self-test checks.
    ISelfTestSource& selfTest;
    /// Control that confirms or rejects the running image.
    IBootControl& control;
    /// Analog window and consent, without which nothing is confirmed.
    ConfirmConditions conditions;
    /// Where a rejection is noted, before it is made.
    ISafeSwitchNote& switchNote;
};

/// Decides once per period whether the running image is confirmed or
/// rejected. An image already confirmed is neither: its checks and its fault
/// are only published. Once it has confirmed, or tried to reject, it does
/// nothing more: a fault after confirmation is left to the watchdog and to
/// the boot guard.
// uses-cert: stamp GOLD 3EE6-227A-697E-970A
class ConfirmCycle {
public:
    /// Binds the cycle to its sources and to the analog-on window.
    ConfirmCycle(ConfirmSources sources,
                 core::Delay<core::s> analogWindow) noexcept;

    /// Counts the hour (analog on, peripherals passed), re-runs the self-test
    /// checks, runs one decision at the given instant, then lets the release
    /// site be asked. The output is muted and the analog domain off before
    /// any rejection. A failed command is returned; a failed confirmation is
    /// retried on the next step, a failed rejection never in this boot: it
    /// asks for the one ordered restart of a trial image instead.
    [[nodiscard]] std::expected<void, BootError> step(
        core::Instant<core::ms> now);

private:
    void observeAnalog(core::Instant<core::ms> now);
    void recheckIfDue(core::Instant<core::ms> now);
    [[nodiscard]] std::expected<void, BootError> decide(
        core::Instant<core::ms> now);
    [[nodiscard]] ConfirmDecision judge(core::Instant<core::ms> now);
    void countHour(const SelfTestReport& report, core::Instant<core::ms> now);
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
