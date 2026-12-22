// uses-cert: stamp-file GOLD 7B14-2DA9-9DEC-744D
/// @file
/// The member of the health card about the confirmation of the image.
#pragma once

#include <optional>

#include "boot/analog_on_window.hpp"
#include "boot/confirm_consent.hpp"
#include "boot/health_section.hpp"
#include "boot/stability_record.hpp"
#include "core/monotonic_clock.hpp"

namespace boot {

/// Writes "confirm": the matured analog-on seconds, the consent and the
/// stable boot write. It reads cached values only and changes nothing.
// uses-cert: stamp GOLD 9DD1-BE34-A082-BA7C
class ConfirmSection final : public IHealthSection {
public:
    /// Reads the window, the consent, the clock and the stable boot write,
    /// which must outlive it.
    ConfirmSection(const AnalogOnWindow& window,
                   const IConfirmConsent& consent,
                   const core::IMonotonicClock& clock,
                   const StabilityRecord& stability) noexcept;

    /// The name of the member, "confirm".
    [[nodiscard]] SectionName name() const override;

    /// The object with "confirm_window_s", "confirm_consent" and
    /// "confirm_stable_write".
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    const AnalogOnWindow& window_;
    const IConfirmConsent& consent_;
    const core::IMonotonicClock& clock_;
    const StabilityRecord& stability_;
};

}  // namespace boot
