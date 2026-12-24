// uses-cert: stamp-file GOLD 2548-BE49-7C14-84B3
/// @file
/// The end of the board on a critical battery: the cause, the ship mode,
/// then the sleep of the ESP32.
#include "composition/orderly_shutdown.hpp"

#include "power/shutdown_constants.hpp"

namespace composition {

// uses-cert: stamp GOLD 5771-7CC0-FE9B-F85A
void OrderlyShutdown::run(power::ShutdownCause cause)
{
    if (step_ != ShutdownStep::Idle) {
        return;
    }
    // The cause is only a note: its failure does not stop the shutdown.
    static_cast<void>(ports_.record.record(cause));
    const bool armed =
        charger_.ship().enter(power::ShipDelay::Delayed).has_value();
    step_ = armed ? ShutdownStep::ShipArmed : ShutdownStep::Sleeping;
    ports_.power.sleepFor(armed ? power::kShipSettleSleep
                                : power::kShutdownRetrySleep);
}

}  // namespace composition
