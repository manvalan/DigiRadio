// uses-cert: stamp-file GOLD 6248-FF78-C514-48BF
/// @file
/// The power checks and the registration of the peripheral checks.
#include "diag_wiring.hpp"

#include "wiring.hpp"

namespace firmware {

/// The charger and the battery judge the same readings.
// uses-cert: stamp GOLD DE49-8BC9-6736-4DC8
PowerChecks::PowerChecks(power::BatteryFitted fitted) noexcept
    : charger(fitted), observers(charger, battery)
{
}

// uses-cert: stamp GOLD 7404-E407-E170-1E5C
void registerPeripheralChecks(Diagnostics& diagnostics)
{
    composition::PeripheralDiagnostics& registry = diagnostics.peripherals;
    PowerChecks& power = *diagnostics.power;
    static_cast<void>(
        registry.add(diag::PeripheralCheck::Charger, power.charger));
    static_cast<void>(
        registry.add(diag::PeripheralCheck::Battery, power.battery));
    static_cast<void>(registry.add(diag::PeripheralCheck::Gauge, power.gauge));
    static_cast<void>(registry.add(diag::PeripheralCheck::Eui64,
                                   diagnostics.platformChecks.eui64));
    static_cast<void>(registry.add(diag::PeripheralCheck::AnalogGate,
                                   diagnostics.analogGate));
}

}  // namespace firmware
