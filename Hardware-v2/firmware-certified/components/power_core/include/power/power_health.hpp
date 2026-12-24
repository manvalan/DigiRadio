// uses-cert: stamp-file GOLD 2F32-193B-898B-A0D6
/// @file
/// The "power" member of the health card.
#pragma once

#include <atomic>
#include <optional>

#include "boot/health_section.hpp"
#include "power/power_status_cell.hpp"
#include "power/shutdown_record.hpp"

namespace power {

/// Writes the last report of the cell: battery_fitted, charge,
/// hold_reason, faults (the present byte of REG0C), source ("usb" when
/// VBUS_GD reads attached, else "none"), soc (the high byte of SOC),
/// cell_mv, gauge, battery (unknown, normal, low or critical) and
/// analog_held (yes while a critical battery refuses the analog power-on)
/// and last_shutdown (none, battery_critical or storage: why the board
/// last switched itself off, as the start found it).
/// What was not read is null, and so is the whole member before the first
/// round. It owns the cell the power monitor publishes
/// into, which the battery reading of the API shares.
// uses-cert: stamp GOLD F806-BD3C-1E74-F1B3
class PowerHealth final : public boot::IHealthSection {
public:
    /// The name of the member.
    [[nodiscard]] boot::SectionName name() const override;

    /// The object of the last report.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

    /// Where the monitor publishes and the other tasks read.
    [[nodiscard]] PowerStatusCell& cell() noexcept;

    /// Records the cause the start found, once, before the server starts.
    void noteLastShutdown(ShutdownCause cause) noexcept;

private:
    PowerStatusCell cell_;
    std::atomic<ShutdownCause> lastShutdown_{ShutdownCause::None};
};

}  // namespace power
