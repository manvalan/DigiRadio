// uses-cert: stamp-file GOLD 2EC5-965E-D6B8-D1CD
/// @file
/// Power rules of an OTA: low transmit power and analog domain off.
#pragma once

#include <cstdint>

#include "platform/analog_gate.hpp"
#include "platform/platform_error.hpp"
#include "power/radio_power.hpp"

namespace power {

/// What the guard acts on. All of it outlives the guard.
// uses-cert: stamp GOLD CE80-996A-E564-7B7C
struct OtaPowerParts {
    /// Transmit power of the Wi-Fi radio.
    IRadioPower& radio;
    /// The only way to switch the analog power.
    platform::AnalogGate& gate;
};

/// Brackets one OTA: begin, then succeeded or failed. The guard never
/// switches the analog domain on: after a failed OTA only a new command of
/// a person does.
// uses-cert: stamp GOLD EA48-D90E-2936-8625
class OtaPowerGuard {
public:
    /// Takes the parts without touching them.
    // uses-cert: stamp GOLD 4026-8688-6D5D-3623
    explicit OtaPowerGuard(const OtaPowerParts& parts) noexcept
        : parts_{parts}
    {
    }

    /// Locks the gate, reduces the transmit power and shuts the analog
    /// domain down; the last two run even if one fails, and the radio error
    /// is returned first. An OTA already begun fails with BadArgument.
    [[nodiscard]] platform::PlatformStatus begin();

    /// Ends a successful OTA. Nothing is restored and the gate stays
    /// locked: a reboot follows.
    void succeeded() noexcept;

    /// Ends a failed OTA: unlocks the gate and restores the normal transmit
    /// power. The analog domain stays off. Without an OTA in progress it
    /// fails with BadArgument and does nothing.
    [[nodiscard]] platform::PlatformStatus failed(std::uint32_t nowMs);

    /// True while the analog domain is off because of an OTA, for health.
    [[nodiscard]] bool analogOffByOta() const noexcept;

private:
    OtaPowerParts parts_;
    /// True between begin and the end of the OTA.
    bool active_{false};
};

}  // namespace power
