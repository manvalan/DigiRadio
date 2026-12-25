// uses-cert: stamp-file GOLD 2CD2-8445-6ACA-5ECC
/// @file
/// The "power" member of the health card.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "core/monotonic_clock.hpp"
#include "power/i_analog_preference.hpp"
#include "power/listening_types.hpp"
#include "power/power_status_cell.hpp"

namespace power {

/// Writes the last report of the cell: battery_fitted, charge,
/// hold_reason, faults (the present byte of REG0C), source ("usb" when
/// VBUS_GD reads attached, else "none"), soc (the high byte of SOC),
/// cell_mv, gauge, battery (unknown, normal, low or critical),
/// charge_limit_mv (REG06 as read back), full_soc (percent with one
/// decimal) and
/// analog_held (yes while a critical battery refuses the analog power-on)
/// and analog_auto (on or off, the stored automatic power-on preference;
/// null until the preference is bound), then listening (off, starting,
/// listening, idle or stopping), idle_off_in_s (seconds before the idle
/// switch-off, null when none is counting) and last_off (none, person,
/// idle, battery_critical, ota, restart or sleep), all three null until the
/// listening is bound.
/// What was not read is null, and so is the whole member before the first
/// round. It owns the cell the power monitor publishes
/// into, which the battery reading of the API shares.
// uses-cert: stamp GOLD C25E-63BE-6DA6-1BF9
class PowerHealth final : public boot::IHealthSection {
public:
    /// The name of the member.
    [[nodiscard]] boot::SectionName name() const override;

    /// The object of the last report.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

    /// Where the monitor publishes and the other tasks read.
    [[nodiscard]] PowerStatusCell& cell() noexcept;

    /// Reads analog_auto from the preference, which must outlive the
    /// section; the store is built after the cell it shares.
    void bindPreference(const IAnalogPreference& preference) noexcept;

    /// Reads the listening from the view at the time of the clock; both
    /// must outlive the section and are built after it.
    void bindListening(const IListeningView& view,
                       const core::IMonotonicClock& clock) noexcept;

private:
    PowerStatusCell cell_;
    const IAnalogPreference* preference_ = nullptr;
    const IListeningView* listening_ = nullptr;
    const core::IMonotonicClock* clock_ = nullptr;
};

}  // namespace power
