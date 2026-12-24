// uses-cert: stamp-file GOLD 2660-3C5B-3143-2712
/// @file
/// The end of the board on a critical battery: the cause, the ship mode,
/// then the sleep of the ESP32.
#pragma once

#include <cstdint>

#include "boot/boot_state_query.hpp"
#include "power/bq25896.hpp"
#include "power/i_power_off.hpp"
#include "power/shutdown_record.hpp"

namespace composition {

/// What the start gives the shutdown. All outlive the power side.
// uses-cert: stamp GOLD 409B-2CCA-2D13-2D12
struct ShutdownPorts {
    /// The sleep of the ESP32.
    power::IPowerOff& power;
    /// Where the cause is written before the ship mode.
    power::IShutdownRecord& record;
    /// Whether the running image is still in trial.
    const boot::IBootStateQuery& image;
};

/// Where the shutdown stands.
enum class ShutdownStep : std::uint8_t {
    /// It has not run.
    Idle,
    /// The ship mode is armed and the ESP32 sleeps until the BATFET opens.
    ShipArmed,
    /// The ship mode could not be written: the ESP32 sleeps an hour.
    Sleeping,
};

/// Runs once: writes the cause (a failed write does not keep the cell
/// draining), arms the ship mode with its delay, then puts the ESP32 to
/// sleep for kShipSettleSleep; when the ship mode cannot be written it
/// sleeps for kShutdownRetrySleep instead.
// uses-cert: stamp GOLD D959-DA2B-289D-1B6B
class OrderlyShutdown {
public:
    /// Takes the charger and the ports without touching them.
    // uses-cert: stamp GOLD 3B5A-BE7D-916F-2507
    OrderlyShutdown(power::Bq25896& charger,
                    const ShutdownPorts& ports) noexcept
        : charger_{charger}, ports_{ports}
    {
    }

    /// Switches the board off for the cause, the first time only.
    void run(power::ShutdownCause cause);

    /// Where the shutdown stands.
    // uses-cert: stamp GOLD 84C5-350A-6C7C-46B3
    [[nodiscard]] ShutdownStep step() const noexcept { return step_; }

private:
    power::Bq25896& charger_;
    ShutdownPorts ports_;
    ShutdownStep step_{ShutdownStep::Idle};
};

}  // namespace composition
