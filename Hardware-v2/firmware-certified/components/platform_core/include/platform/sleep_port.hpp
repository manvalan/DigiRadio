// uses-cert: stamp-file GOLD F524-9518-A584-FB46
/// @file
/// The light sleep of the board, as the long press asks it
/// (tasto-lungo-sonno.md, 4.3).
#pragma once

#include <cstdint>
#include <optional>

#include "core/quantity.hpp"
#include "core/units.hpp"
#include "platform/platform_error.hpp"

namespace platform {

/// What ended the light sleep.
enum class WakeCause : std::uint8_t {
    /// The BOOT button was pressed.
    Button,
    /// The timer of the plan ran out.
    Timer,
    /// PWR_ALERT went low: the charger or the gauge asks for attention.
    PowerAlert,
    /// Anything else.
    Other,
};

/// How the board sleeps.
// uses-cert: stamp GOLD 3EB6-4B17-4ADC-CE42
struct SleepRequest {
    /// When the timer wakes it; without one, only the button and
    /// PWR_ALERT do.
    std::optional<core::Delay<core::s>> timer;
};

/// The light sleep of the chip. One task calls it.
// uses-cert: stamp GOLD 484E-562B-99E7-32D6
class ISleepPort {
public:
    /// Implementations are released through this interface.
    virtual ~ISleepPort() = default;

    /// Stops Wi-Fi and BLE, holds ENABLE_ANALOG low and takes the sleeping
    /// task out of the watchdog. On a failure what was done stays done:
    /// resume undoes it.
    [[nodiscard]] virtual PlatformStatus prepare() = 0;

    /// Sleeps until a wake source fires, and says which.
    [[nodiscard]] virtual WakeCause sleep(const SleepRequest& request) = 0;

    /// Undoes prepare, also a part of it: the watchdog, Wi-Fi and BLE
    /// come back.
    [[nodiscard]] virtual PlatformStatus resume() = 0;

    /// Restarts the board.
    virtual void restart() = 0;
};

}  // namespace platform
