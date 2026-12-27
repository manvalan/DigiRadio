// uses-cert: stamp-file GOLD F45F-239B-4640-EFFA
/// @file
/// The part of the light sleep that only the chip can do
/// (tasto-lungo-sonno.md, P7b).
#pragma once

#include "platform/platform_error.hpp"
#include "platform/sleep_port.hpp"

namespace platform {

/// The chip side of the light sleep. One task calls it.
// uses-cert: stamp GOLD 8550-EB94-9530-01FD
class IChipSleep {
public:
    /// Implementations are released through this interface.
    virtual ~IChipSleep() = default;

    /// Takes the calling task out of the watchdog, holds ENABLE_ANALOG low
    /// and arms the button and PWR_ALERT as wake sources. On a failure
    /// what was done stays done: wake undoes it.
    [[nodiscard]] virtual PlatformStatus quiet() = 0;

    /// Sleeps until a wake source fires, and says which.
    [[nodiscard]] virtual WakeCause sleep(const SleepRequest& request) = 0;

    /// Undoes quiet, also a part of it: disarms the wake sources, releases
    /// the hold of ENABLE_ANALOG with the pin kept low and puts the task
    /// back in the watchdog.
    [[nodiscard]] virtual PlatformStatus wake() = 0;

    /// Restarts the board.
    virtual void restart() = 0;
};

}  // namespace platform
