// uses-cert: stamp-file GOLD 3CE5-21AB-6B79-EF9C
/// @file
/// The power checks and the registration of the peripheral checks.
#include "diag_wiring.hpp"

#include "wiring.hpp"

namespace firmware {

/// The charger and the battery judge the same readings.
// uses-cert: stamp GOLD CAE8-F8FE-C023-0D6A
PowerChecks::PowerChecks(power::BatteryFitted fitted) noexcept
    : charger(fitted), observers(charger, battery)
{
}

// uses-cert: stamp GOLD 4C2F-DAD5-E9C0-E59E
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
