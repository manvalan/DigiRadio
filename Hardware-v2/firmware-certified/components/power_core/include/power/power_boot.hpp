// uses-cert: stamp-file GOLD 56FB-E9B6-DDC8-2B3B
/// @file
/// First steps of the power parts at start-up.
#pragma once

#include "platform/analog_gate.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896.hpp"
#include "power/charge_limit.hpp"

namespace power {

/// What the start-up acts on. The gate and the charger outlive it.
// uses-cert: stamp GOLD EF39-571F-113E-3FDB
struct PowerBootParts {
    /// Gate of the analog domain.
    platform::AnalogGate& gate;
    /// The charger.
    Bq25896& charger;
    /// Charge current to ask of the charger.
    ChargeLimit limit;
};

/// Brings the power parts to their safe state. It takes no command, so it
/// cannot switch the analog domain on.
// uses-cert: stamp GOLD A07E-5D5F-6F22-D836
class PowerBoot {
public:
    /// Takes the parts without touching them.
    // uses-cert: stamp GOLD DCC6-F810-E895-7DDF
    explicit PowerBoot(const PowerBootParts& parts) noexcept : parts_{parts}
    {
    }

    /// First AnalogGate::bootSafe(), which drives ENABLE_ANALOG low and is
    /// the first act of the platform; then the safe charge configuration,
    /// the first act of the power chapter. Both always run. The first error
    /// is returned, otherwise the report of the charger.
    [[nodiscard]] platform::PlatformResult<StartupReport> run();

private:
    PowerBootParts parts_;
};

}  // namespace power
