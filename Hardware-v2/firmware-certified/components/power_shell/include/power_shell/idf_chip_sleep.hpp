// uses-cert: stamp-file GOLD A9BD-43AC-3D06-4EEC
/// @file
/// The chip side of the light sleep through ESP-IDF (tasto-lungo-sonno.md,
/// P7b). A thin adapter: the order and the decisions live in
/// composition::PausingSleepPort.
#pragma once

#include <cstdint>

#include "platform/chip_sleep.hpp"

namespace power_shell {

/// Watchdog, ENABLE_ANALOG, wake sources and restart of the ESP32-S31.
/// One task calls it: the services loop.
// uses-cert: stamp GOLD 58EA-24AF-8A5E-47E6
class IdfChipSleep final : public platform::IChipSleep {
public:
    /// Out of the watchdog if subscribed, ENABLE_ANALOG low and held, the
    /// button and PWR_ALERT armed as low-level wakes.
    [[nodiscard]] platform::PlatformStatus quiet() override;

    /// The timer of the request, then the light sleep.
    [[nodiscard]] platform::WakeCause sleep(
        const platform::SleepRequest& request) override;

    /// Disarms, writes ENABLE_ANALOG low before releasing its hold, and
    /// subscribes again the task that quiet took out.
    [[nodiscard]] platform::PlatformStatus wake() override;

    /// esp_restart.
    void restart() override;

private:
    /// Whether quiet found the task in the watchdog.
    enum class Watched : std::uint8_t { No, Yes };

    /// The low-level wakes of the button and of PWR_ALERT.
    [[nodiscard]] static platform::PlatformStatus armWakes() noexcept;

    /// The two wakes off again.
    [[nodiscard]] static platform::PlatformStatus disarmWakes() noexcept;

    /// Puts the task back in the watchdog if quiet took it out.
    [[nodiscard]] platform::PlatformStatus rewatch() noexcept;

    Watched watched_{Watched::No};
};

}  // namespace power_shell
