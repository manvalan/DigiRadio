// uses-cert: stamp-file GOLD 6331-1FDB-29DD-E7A3
/// @file
/// The end of the board on a critical battery: the cause, the ship mode,
/// then the sleep of the ESP32.
#include "composition/orderly_shutdown.hpp"

#include "power/shutdown_constants.hpp"

namespace composition {

// uses-cert: stamp GOLD 332D-AB9D-77C2-46F6
void OrderlyShutdown::run(power::ShutdownCause cause)
{
    if (step_ != ShutdownStep::Idle) {
        return;
    }
    // The cause is only a note: its failure does not stop the shutdown.
    static_cast<void>(ports_.record.record(cause));
    const auto shipped = charger_.ship().enter(power::ShipDelay::Delayed);
    if (shipped.has_value() && *shipped != power::ShipOutcome::Armed) {
        static_cast<void>(ports_.record.record(power::ShutdownCause::None));
        return;
    }
    const bool armed = shipped.has_value();
    step_ = armed ? ShutdownStep::ShipArmed : ShutdownStep::Sleeping;
    ports_.power.sleepFor(armed ? power::kShipSettleSleep
                                : power::kShutdownRetrySleep);
}

// uses-cert: stamp GOLD 5E8F-FD9C-D2EB-7AD8
void OrderlyShutdown::reconnect()
{
    // A failed read is tried again on the next round with input.
    static_cast<void>(charger_.ship().reconnect());
}

}  // namespace composition
