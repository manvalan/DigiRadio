// uses-cert: stamp-file GOLD E29C-577C-9839-DB75
/// @file
/// The member of the health card about the confirmation of the image.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "boot/analog_on_window.hpp"
#include "boot/confirm_consent.hpp"
#include "boot/health_section.hpp"
#include "core/monotonic_clock.hpp"

namespace boot {

/// Writes "confirm": the matured analog-on seconds and the consent. It reads
/// cached values only and changes nothing.
// uses-cert: stamp GOLD 48B0-D81A-CCE6-3552
class ConfirmSection final : public IHealthSection {
public:
    /// Reads the window, the consent and the clock, which must outlive it.
    ConfirmSection(const AnalogOnWindow& window,
                   const IConfirmConsent& consent,
                   const core::IMonotonicClock& clock) noexcept;

    /// The name of the member, "confirm".
    [[nodiscard]] std::string_view name() const override;

    /// The object with "confirm_window_s" and "confirm_consent".
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const AnalogOnWindow& window_;
    const IConfirmConsent& consent_;
    const core::IMonotonicClock& clock_;
};

}  // namespace boot
