// uses-cert: stamp-file GOLD E803-0B2E-3DF4-FA2C
/// @file
/// Construction of the platform groups, without any I/O but the bus open.

#include "platform_side.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

namespace firmware {

namespace {

/// One pin for each entry of the list; the pins are not touched.
template <std::size_t... Index>
// uses-cert: stamp GOLD B42B-3FED-789F-83C6
std::array<platform_shell::IdfGpioPin, sizeof...(Index)> analogPinsOf(
    std::index_sequence<Index...> /*order*/)
{
    return {platform_shell::IdfGpioPin{platform::kAnalogDomainPins[Index]}...};
}

}  // namespace

/// Entry i of the list is the pin of kAnalogDomainPins[i].
// uses-cert: stamp GOLD 0654-4515-5D08-5A7A
AnalogPinSet::AnalogPinSet()
    : pins(analogPinsOf(
          std::make_index_sequence<platform::kAnalogDomainPins.size()>{}))
{
    std::ranges::transform(pins, list.begin(),
                           [](platform_shell::IdfGpioPin& pin) {
                               return static_cast<platform::IGpioPin*>(&pin);
                           });
}

/// The open is the only I/O, and it runs in the start step.
// uses-cert: stamp GOLD AB0A-71E7-42BC-601E
OpenedI2cBus::OpenedI2cBus(const platform_shell::I2cBusPins& pins)
    : result(platform_shell::IdfI2cBus::open(pins))
{
}

/// The boot asks for the highest safe limit; the charge stays off until
/// the charge keeper decides. The gauge shares the bus of the charger.
// uses-cert: stamp GOLD 1145-7EC6-4AFC-999E
ChargeSide::ChargeSide(platform::AnalogGate& gate, platform::II2cBus& bus)
    : charger(bus),
      boot(power::PowerBootParts{
          gate, charger,
          *power::ChargeLimit::make(power::kMaxCharge)}),
      alertPin(platform::kPinPowerAlert),
      gauge(bus),
      alert(alertPin)
{
}

/// The EEPROM waits with the ESP-IDF clock and gives the processor away.
// uses-cert: stamp GOLD 488F-F900-AA21-32F9
MemorySide::MemorySide(platform::II2cBus& bus)
    : clock(), yield(), eeprom(storage::Eeprom24::Parts{bus, clock, yield})
{
}

/// The gate is built over the switch and the pins; the drivers over the
/// late bus, so nothing here touches a pin or the bus.
// uses-cert: stamp GOLD 72BF-6B41-6697-6420
PlatformSide::PlatformSide()
    : enable(platform::kPinEnableAnalog),
      rails(enable),
      analog(),
      gate(rails, analog.list),
      bus(),
      charge(gate, bus.late),
      memory(bus.late)
{
}

}  // namespace firmware
