// uses-cert: stamp-file GOLD 670F-238B-ED51-89E1
/// @file
/// Power rules of an OTA: low transmit power and analog domain off.
#pragma once

#include <cstdint>
#include <optional>

#include "platform/analog_gate.hpp"
#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "platform/power_rails.hpp"
#include "power/radio_power.hpp"

namespace power {

/// What the guard acts on. All of it outlives the guard.
// uses-cert: stamp GOLD 62AB-BD9B-44AF-99A1
struct OtaPowerParts {
    /// Transmit power of the Wi-Fi radio.
    IRadioPower& radio;
    /// The only way to cut the analog power.
    platform::AnalogGate& gate;
    /// Switch of the analog power, the one the gate cuts.
    platform::PowerRails& rails;
};

/// Brackets one OTA: begin, then succeeded or failed. The analog domain is
/// never switched on by itself: a failed OTA switches it back only with the
/// command that had switched it on before the OTA.
// uses-cert: stamp GOLD 682A-3E96-40AD-7C27
class OtaPowerGuard {
public:
    /// Takes the parts without touching them.
    // uses-cert: stamp GOLD 4026-8688-6D5D-3623
    explicit OtaPowerGuard(const OtaPowerParts& parts) noexcept
        : parts_{parts}
    {
    }

    /// Reduces the transmit power and shuts the analog domain down; both
    /// run even if one fails, and the radio error is returned first.
    /// analogCommand is the command that switched the domain on, or empty
    /// when it is off; it is dropped if the domain is in fact off. An OTA
    /// already begun fails with BadArgument.
    [[nodiscard]] platform::PlatformStatus begin(
        std::optional<platform::ExplicitCommand> analogCommand);

    /// Ends a successful OTA. Nothing is restored: a reboot follows.
    void succeeded() noexcept;

    /// Ends a failed OTA: restores the normal transmit power and, only with
    /// a kept command, the analog domain. Both run even if one fails, and
    /// the radio error is returned first. Without an OTA in progress it
    /// fails with BadArgument and does nothing.
    [[nodiscard]] platform::PlatformStatus failed(std::uint32_t nowMs);

private:
    /// Switches the analog domain on again if a command was kept.
    [[nodiscard]] platform::PlatformStatus restoreAnalog(
        std::uint32_t nowMs);

    OtaPowerParts parts_;
    /// Command to switch the analog domain back on after a failure.
    std::optional<platform::ExplicitCommand> restore_;
    /// True between begin and the end of the OTA.
    bool active_{false};
};

}  // namespace power
