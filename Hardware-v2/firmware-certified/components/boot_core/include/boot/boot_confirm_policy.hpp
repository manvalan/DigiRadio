// uses-cert: stamp-file GOLD 926C-498D-5388-488C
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
// uses-cert: stamp GOLD 1C50-9460-2C06-D259
struct ConfirmEvidence {
    /// Continuous time with the analog domain on in this boot.
    core::Delay<core::s> analogOn;
    /// Consent of the owner for the running image.
    ConfirmConsent consent;
    /// What that consent allows: the hour, or the short window.
    ConsentScope scope;
    /// Write that marks the boot as stable.
    StableWrite stableWrite;
};

/// Confirms a boot only after the window of its consent with the analog
/// domain on: one hour for a Trial, kReleaseAnalogWindow for a Release. The
/// stable boot must be written, every check passed and the consent given. A
/// fault rejects at once and is never waited out.
// uses-cert: stamp GOLD 7171-1579-B2CD-92CB
class BootConfirmPolicy {
public:
    /// Sets the analog-on time a boot needs before it may be confirmed. A
    /// window shorter than the approved minimum is raised to that minimum.
    explicit BootConfirmPolicy(core::Delay<core::s> analogWindow) noexcept;

    /// True when the owner may give the consent: no fault, the hour
    /// matured, the stable boot written, the board connected and every check
    /// passed.
    [[nodiscard]] bool isReady(const HealthSnapshot& health,
                               const SelfTestReport& report,
                               const ConfirmEvidence& evidence) const noexcept;

    /// True when the site may be asked: the same conditions with the short
    /// window. A Trial consent it gives still waits for the hour.
    [[nodiscard]] bool isReadyToAsk(
        const HealthSnapshot& health, const SelfTestReport& report,
        const ConfirmEvidence& evidence) const noexcept;

    /// Decides what to do with the image, given the health, the self-test and
    /// the evidence.
    [[nodiscard]] ConfirmDecision evaluate(
        const HealthSnapshot& health, const SelfTestReport& report,
        const ConfirmEvidence& evidence) const noexcept;

    /// The analog-on time the scope needs: the hour for a Trial, the short
    /// window for a Release.
    [[nodiscard]] core::Delay<core::s> windowOf(
        ConsentScope scope) const noexcept;

private:
    [[nodiscard]] bool meets(const HealthSnapshot& health,
                             const SelfTestReport& report,
                             const ConfirmEvidence& evidence,
                             core::Delay<core::s> window) const noexcept;

    core::Delay<core::s> analogWindow_;
};

}  // namespace boot
