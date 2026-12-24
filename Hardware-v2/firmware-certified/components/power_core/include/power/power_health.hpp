// uses-cert: stamp-file GOLD 316B-4F43-C0E6-FD91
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
/// cell_mv, gauge, battery (unknown, normal, low or critical) and
/// analog_held (yes while a critical battery refuses the analog power-on)
/// and analog_auto (on or off, the stored automatic power-on preference;
/// null until the preference is bound).
/// What was not read is null, and so is the whole member before the first
/// round. It owns the cell the power monitor publishes
/// into, which the battery reading of the API shares.
// uses-cert: stamp GOLD FCB2-54FC-40A0-31A4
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
