// uses-cert: stamp-file GOLD B49D-4B70-5D94-AEFF
/// @file
/// Construction of the platform groups, without any I/O but the bus open.

#include "platform_side.hpp"

namespace firmware {

/// The open is the only I/O, and it runs in the start step.
// uses-cert: stamp GOLD ECB1-7F43-9603-97C9
OpenedI2cBus::OpenedI2cBus(const platform_shell::I2cBusPins& pins)
    : result(platform_shell::IdfI2cBus::open(pins))
{
}

/// The boot asks for the highest safe limit; the charge stays off until
/// the charge keeper decides. The gauge shares the bus of the charger.
// uses-cert: stamp GOLD D67E-9440-0365-F4D9
ChargeSide::ChargeSide(platform::AnalogGate& gate, platform::II2cBus& bus)
    : charger(bus),
      limit(*power::ChargeLimit::make(power::kMaxCharge)),
      boot(power::PowerBootParts{gate, charger, limit}),
      alertPin(platform::kPinPowerAlert),
      gauge(bus),
      alert(alertPin),
      dieTemperature(power_shell::openDieSensor().value_or(nullptr))
{
}

/// The EEPROM waits with the ESP-IDF clock and gives the processor away.
// uses-cert: stamp GOLD E08E-F2FD-2CD6-4796
MemorySide::MemorySide(platform::II2cBus& bus)
    : clock(), yield(), eeprom(storage::Eeprom24::Parts{bus, clock, yield})
{
}

/// The gate is built over the switch and the pins; the drivers over the
/// late bus, so nothing here touches a pin or the bus.
// uses-cert: stamp GOLD 4B7B-8D51-AFF0-6746
PlatformSide::PlatformSide(const core::IRestartPending& restart)
    : enable(platform::kPinEnableAnalog),
      rails(enable),
      analog(),
      gate(rails, analog.pins(), restart),
      bus(),
      charge(gate, bus.late),
      memory(bus.late)
{
}

}  // namespace firmware
