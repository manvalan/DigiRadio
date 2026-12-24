// uses-cert: stamp-file GOLD 869D-CAB7-B06A-766F
/// @file
/// The "power" member of the health card.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "power/i_analog_preference.hpp"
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
/// null until the preference is bound).
/// What was not read is null, and so is the whole member before the first
/// round. It owns the cell the power monitor publishes
/// into, which the battery reading of the API shares.
// uses-cert: stamp GOLD DF26-2A7F-4A42-39B1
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

private:
    PowerStatusCell cell_;
    const IAnalogPreference* preference_ = nullptr;
};

}  // namespace power
