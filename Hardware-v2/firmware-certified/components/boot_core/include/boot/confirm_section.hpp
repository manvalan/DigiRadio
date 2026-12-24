// uses-cert: stamp-file GOLD C638-A75D-46ED-0BA0
/// @file
/// The member of the health card about the confirmation of the image.
#pragma once

#include <optional>

#include "boot/analog_on_window.hpp"
#include "boot/confirm_consent.hpp"
#include "boot/confirm_progress.hpp"
#include "boot/health_section.hpp"
#include "boot/site_consent_hook.hpp"
#include "boot/stability_record.hpp"
#include "core/monotonic_clock.hpp"

namespace boot {

/// What the section reads, which must outlive it.
// uses-cert: stamp GOLD A4E0-468C-796E-228B
struct ConfirmReadings {
    /// Window that counts the analog-on time.
    const AnalogOnWindow& window;
    /// Consent of this boot.
    const IConfirmConsent& consent;
    /// Stable boot write.
    const StabilityRecord& stability;
    /// Answer of the release site.
    const SiteConsentHook& site;
    /// Fault of the confirmation, published by the cycle.
    const ConfirmProgress& progress;
};

/// Writes "confirm": the matured analog-on seconds, the consent and who
/// gave it, the stable boot write, the answer of the site and the fault,
/// if any. It reads cached values only and changes nothing.
// uses-cert: stamp GOLD C987-E04E-3626-7B81
class ConfirmSection final : public IHealthSection {
public:
    /// Reads the parts and the clock, which must outlive the section.
    ConfirmSection(ConfirmReadings readings,
                   const core::IMonotonicClock& clock) noexcept;

    /// The name of the member, "confirm".
    [[nodiscard]] SectionName name() const override;

    /// The object with "confirm_window_s", "confirm_consent",
    /// "confirm_consent_from", "confirm_stable_write", "confirm_site",
    /// "confirm_fault", "confirm_scope" (trial or release) and
    /// "confirm_waiting" (none, listening, checks or site).
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    ConfirmReadings readings_;
    const core::IMonotonicClock& clock_;
};

}  // namespace boot
