// uses-cert: stamp-file GOLD 0480-C2D2-B69B-7E1F
/// @file
/// The member of the health card about the confirmation of the image.
#pragma once

#include <optional>

#include "boot/analog_on_window.hpp"
#include "boot/confirm_consent.hpp"
#include "boot/health_section.hpp"
#include "core/monotonic_clock.hpp"

namespace boot {

/// Writes "confirm": the matured analog-on seconds and the consent. It reads
/// cached values only and changes nothing.
// uses-cert: stamp GOLD 81B6-8169-56F4-7E0F
class ConfirmSection final : public IHealthSection {
public:
    /// Reads the window, the consent and the clock, which must outlive it.
    ConfirmSection(const AnalogOnWindow& window,
                   const IConfirmConsent& consent,
                   const core::IMonotonicClock& clock) noexcept;

    /// The name of the member, "confirm".
    [[nodiscard]] SectionName name() const override;

    /// The object with "confirm_window_s" and "confirm_consent".
    [[nodiscard]] std::optional<SectionValue> renderValue() const override;

private:
    const AnalogOnWindow& window_;
    const IConfirmConsent& consent_;
    const core::IMonotonicClock& clock_;
};

}  // namespace boot
