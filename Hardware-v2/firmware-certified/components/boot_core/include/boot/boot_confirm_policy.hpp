// uses-cert: stamp-file GOLD D05A-8949-3B81-6AF0
/// @file
/// Decision to confirm, wait for or reject the image that is running.
#pragma once

#include <cstdint>

#include "boot/confirm_consent.hpp"
#include "boot/health_snapshot.hpp"
#include "core/quantity.hpp"
#include "boot/self_test_report.hpp"
#include "boot/stability_record.hpp"

namespace boot {

/// What the boot path does with the running image.
enum class ConfirmDecision { Wait, Confirm, Reject };

/// What the owner, the analog domain and the boot say about the
/// confirmation.
// uses-cert: stamp GOLD 3A10-4A70-DE86-8C83
struct ConfirmEvidence {
    /// Continuous time with the analog domain on in this boot.
    core::Delay<core::s> analogOn;
    /// Consent of the owner for the running image.
    ConfirmConsent consent;
    /// Write that marks the boot as stable.
    StableWrite stableWrite;
};

/// Confirms a boot only after one hour with the analog domain on, with the
/// stable boot written, every check passed, no hold on the report and the
/// consent given. A fault rejects at once and is never waited out.
// uses-cert: stamp GOLD 9FC8-6AB6-6423-702C
class BootConfirmPolicy {
public:
    /// Sets the analog-on time a boot needs before it may be confirmed. A
    /// window shorter than the approved minimum is raised to that minimum.
    explicit BootConfirmPolicy(core::Delay<core::s> analogWindow) noexcept;

    /// True when only the consent may still be missing: no fault, the hour
    /// matured, the stable boot written, the board connected, every check
    /// passed and no hold on the report.
    [[nodiscard]] bool isReady(const HealthSnapshot& health,
                               const SelfTestReport& report,
                               const ConfirmEvidence& evidence) const noexcept;

    /// Decides what to do with the image, given the health, the self-test and
    /// the evidence.
    [[nodiscard]] ConfirmDecision evaluate(
        const HealthSnapshot& health, const SelfTestReport& report,
        const ConfirmEvidence& evidence) const noexcept;

private:
    core::Delay<core::s> analogWindow_;
};

}  // namespace boot
