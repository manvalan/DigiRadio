// uses-cert: stamp-file GOLD DF0A-7AE2-48F9-0197
/// @file
/// The member of the health card about the confirmation of the image.
#pragma once

#include <optional>

#include "boot/analog_on_window.hpp"
#include "boot/confirm_consent.hpp"
#include "boot/health_section.hpp"
#include "boot/site_consent_hook.hpp"
#include "boot/stability_record.hpp"
#include "core/monotonic_clock.hpp"

namespace boot {

/// What the section reads, which must outlive it.
// uses-cert: stamp GOLD 91B7-F403-9944-492A
struct ConfirmReadings {
    /// Window that counts the analog-on time.
    const AnalogOnWindow& window;
    /// Consent of this boot.
    const IConfirmConsent& consent;
    /// Stable boot write.
    const StabilityRecord& stability;
    /// Answer of the release site.
    const SiteConsentHook& site;
};

/// Writes "confirm": the matured analog-on seconds, the consent, the
/// stable boot write and the answer of the site. It reads cached values
/// only and changes nothing.
// uses-cert: stamp GOLD 3770-F21A-5C78-8324
class ConfirmSection final : public IHealthSection {
public:
    /// Reads the parts and the clock, which must outlive the section.
    ConfirmSection(ConfirmReadings readings,
                   const core::IMonotonicClock& clock) noexcept;

    /// The name of the member, "confirm".
    [[nodiscard]] SectionName name() const override;

    /// The object with "confirm_window_s", "confirm_consent",
    /// "confirm_stable_write" and "confirm_site".
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    ConfirmReadings readings_;
    const core::IMonotonicClock& clock_;
};

}  // namespace boot
