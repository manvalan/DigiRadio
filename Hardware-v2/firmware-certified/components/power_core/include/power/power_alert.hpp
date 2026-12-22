// uses-cert: stamp-file GOLD 7055-0D20-0993-3240
/// @file
/// Debounced reading of the PWR_ALERT line of the power devices.
#pragma once

#include <cstdint>
#include <optional>

#include "platform/gpio_pin.hpp"

namespace power {

/// What the alert line says.
enum class AlertState : std::uint8_t {
    /// The line is high: nobody asks for attention.
    Idle,
    /// The line has been low for kAlertDebounce.
    Active,
    /// The line could not be read, or was never read as settled.
    Unknown,
};

/// PWR_ALERT (GPIO7): open-drain, active low, pulled up by R11 and shared
/// by the MAX17048 ALRT and the BQ25896 INT outputs. A low shorter than
/// kAlertDebounce is ignored.
/// Deferred until after Thursday, per the Architect: edge capture of the
/// BQ25896 INT pulse (about 256 us), which level sampling can miss.
// uses-cert: stamp GOLD 64A9-D451-6762-86E1
class PowerAlert {
public:
    /// Uses the line without reading it yet; the state is Unknown.
    // uses-cert: stamp GOLD FB8F-B96E-29DC-FA5C
    explicit PowerAlert(const platform::IGpioPin& alertPin) noexcept
        : alertPin_{alertPin}
    {
    }

    /// Reads the line once. A high level is Idle at once. A low level
    /// counts once it has been seen for kAlertDebounce; until then the
    /// state does not change. A read error is Unknown and restarts the
    /// debounce. The clock may wrap between two samples.
    void sample(std::uint32_t nowMs);

    /// State after the last sample.
    [[nodiscard]] AlertState state() const noexcept;

    /// True only in the Active state; false does not mean Idle.
    [[nodiscard]] bool active() const noexcept;

private:
    /// Forgets the running low and takes the state.
    void restart(AlertState state) noexcept;

    /// Times a low level and turns it into Active.
    void holdLow(std::uint32_t nowMs) noexcept;

    const platform::IGpioPin& alertPin_;
    /// Clock reading of the first sample of the running low.
    std::optional<std::uint32_t> lowSinceMs_;
    AlertState state_{AlertState::Unknown};
};

}  // namespace power
