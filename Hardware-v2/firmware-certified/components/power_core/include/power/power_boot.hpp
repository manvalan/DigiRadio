// uses-cert: stamp-file GOLD 6148-CD0C-4848-243C
/// @file
/// First steps of the power parts at start-up.
#pragma once

#include "platform/analog_gate.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896.hpp"
#include "power/charge_limit.hpp"

namespace power {

/// What the start-up acts on. The gate and the charger outlive it.
// uses-cert: stamp GOLD DB06-87F7-21DB-2335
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
// uses-cert: stamp GOLD 1425-14E3-DD21-A423
class PowerBoot {
public:
    /// Takes the parts without touching them.
    // uses-cert: stamp GOLD FB41-EA05-CE21-F2E7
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
