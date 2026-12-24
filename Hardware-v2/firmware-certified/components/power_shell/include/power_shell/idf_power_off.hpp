// uses-cert: stamp-file GOLD 4670-E867-A358-EDD4
/// @file
/// The deep sleep of the ESP32 that ends a shutdown.
#pragma once

#include "power/i_power_off.hpp"

namespace power_shell {

/// Deep sleep with the timer as the only wake source. ENABLE_ANALOG floats
/// in deep sleep and R22 holds it low, so the analog domain stays off.
// uses-cert: stamp GOLD BC5E-3336-32F3-0F69
class IdfPowerOff final : public power::IPowerOff {
public:
    /// Disables every wake source, arms the timer and sleeps; it does not
    /// return.
    void sleepFor(core::Delay<core::s> span) override;
};

}  // namespace power_shell
