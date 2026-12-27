// uses-cert: stamp-file GOLD 32B2-C569-7922-0DE1
/// @file
/// The battery shutdown as a step of the services loop.
#pragma once

#include <optional>

#include "boot/modem_power.hpp"
#include "core/periodic.hpp"
#include "power/battery_state.hpp"
#include "power/i_analog_control.hpp"
#include "power/ship_mode_entry.hpp"

namespace composition {

/// Whether the battery shutdown is built into this image: Off takes it
/// out whole (ship-mode-batteria.md, way back).
enum class ShipModeSwitch : std::uint8_t { Off, On };

/// What the job reads and acts through. All of it outlives the job.
// uses-cert: stamp GOLD A849-7873-9689-049E
struct ShipJobParts {
    /// The sequence of the shutdown.
    power::ShipModeEntry& entry;
    /// The analog domain, only asked.
    const power::IAnalogControl& control;
    /// The modem saving of a refused shutdown.
    boot::IModemPower& modem;
    /// Whether the shutdown is built in.
    ShipModeSwitch switched{ShipModeSwitch::On};
};

/// Runs the shutdown after the battery cut-off: a shutdown starts only
/// with the analog domain off; once started it runs to its end. A refused
/// shutdown saves the modem power, and the saving ends with the refusal.
// uses-cert: stamp GOLD 6323-4B95-1E31-1E32
class ShipModeJob final : public core::IPeriodic {
public:
    /// Takes the parts; touches nothing.
    // uses-cert: stamp GOLD 2D9F-0156-7F06-7C20
    explicit ShipModeJob(const ShipJobParts& parts) noexcept : parts_{parts}
    {
    }

    /// One round of the shutdown.
    void tick(core::Instant<core::ms> now) override;

private:
    /// Saves the modem power while refused, restores it after.
    void keepModem();

    /// Lowers the modem to the minimum saving, keeping the one before.
    void saveModem();

    /// Gives the modem back the saving it had before.
    void restoreModem();

    ShipJobParts parts_;
    /// The saving before the refusal, while the job holds the modem.
    std::optional<boot::ModemSaving> before_;
};

}  // namespace composition
