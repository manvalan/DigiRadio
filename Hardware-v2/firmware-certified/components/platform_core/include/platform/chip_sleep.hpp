// uses-cert: stamp-file GOLD F9D2-5C2E-35A4-9BB1
/// @file
/// The part of the light sleep that only the chip can do
/// (tasto-lungo-sonno.md, P7b).
#pragma once

#include "platform/platform_error.hpp"
#include "platform/sleep_port.hpp"

namespace platform {

/// The chip side of the light sleep. One task calls it.
// uses-cert: stamp GOLD 354E-0DC3-4E71-43D6
class IChipSleep {
public:
    /// Implementations are released through this interface.
    virtual ~IChipSleep() = default;

    /// Holds ENABLE_ANALOG low, arms the button and PWR_ALERT as wake
    /// sources and, as the last step before the sleep, takes the calling
    /// task out of the watchdog. On a failure what was done stays done:
    /// wake undoes it.
    [[nodiscard]] virtual PlatformStatus quiet() = 0;

    /// Sleeps until a wake source fires, and says which.
    [[nodiscard]] virtual WakeCause sleep(const SleepRequest& request) = 0;

    /// Undoes quiet, also a part of it: first puts the task back in the
    /// watchdog, then disarms the wake sources and releases the hold of
    /// ENABLE_ANALOG with the pin kept low.
    [[nodiscard]] virtual PlatformStatus wake() = 0;

    /// Restarts the board.
    virtual void restart() = 0;
};

}  // namespace platform
