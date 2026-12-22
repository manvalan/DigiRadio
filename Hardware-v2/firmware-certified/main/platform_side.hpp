// uses-cert: stamp-file GOLD D2D0-EECB-57A3-72F0
/// @file
/// The platform groups of the board: the analog power switch and pins, the
/// gate over them, the I2C bus, the charger and the EEPROM.
#pragma once

#include <array>
#include <optional>

#include "composition/late_i2c_bus.hpp"
#include "platform/analog_gate.hpp"
#include "platform/board_constants.hpp"
#include "platform/power_rails.hpp"
#include "platform_shell/idf_gpio_pin.hpp"
#include "platform_shell/idf_i2c_bus.hpp"
#include "power/bq25896.hpp"
#include "power/bq25896_registers.hpp"
#include "power/charge_limit.hpp"
#include "power/max17048.hpp"
#include "power/power_alert.hpp"
#include "power/power_boot.hpp"
#include "storage/eeprom24.hpp"
#include "storage_shell/idf_clock.hpp"
#include "storage_shell/idf_yield.hpp"

namespace firmware {

/// One ESP-IDF pin for each entry of kAnalogDomainPins, and the list of
/// them that the gate takes: list[i] is the pin of kAnalogDomainPins[i].
// uses-cert: stamp GOLD 2FA2-69C9-3719-E9AB
struct AnalogPinSet {
    /// Builds the pins without touching them and binds the list.
    AnalogPinSet();
    /// The pins, in the order of kAnalogDomainPins.
    std::array<platform_shell::IdfGpioPin, platform::kAnalogDomainPins.size()>
        pins;
    /// Pointers to the pins, the form the gate takes.
    std::array<platform::IGpioPin*, platform::kAnalogDomainPins.size()> list{};
};

/// The I2C bus as ESP-IDF opened it, or the error of the open. Built only
/// by the start step that opens the bus, never with the board.
// uses-cert: stamp GOLD A500-2888-1F0D-3B6D
struct OpenedI2cBus {
    /// Opens the bus on the board pins.
    explicit OpenedI2cBus(const platform_shell::I2cBusPins& pins);
    /// The bus, or why it did not open.
    platform::PlatformResult<platform_shell::IdfI2cBus> result;
};

/// The I2C bus of the board: the drivers are built over the late bus, which
/// the start attaches to the real one once it is open.
// uses-cert: stamp GOLD ECAF-14DB-2A33-DB89
struct BusSide {
    /// What the drivers use.
    composition::LateI2cBus late;
    /// The real bus, opened by the start.
    std::optional<OpenedI2cBus> opened;
};

/// The charger and the power boot that leaves the analog domain off and
/// the charge configured and off, with the gauge and the alert line.
// uses-cert: stamp GOLD CB47-0846-1034-9AE8
struct ChargeSide {
    /// Builds the charger over the bus and the boot over the gate.
    ChargeSide(platform::AnalogGate& gate, platform::II2cBus& bus);
    /// The charger.
    power::Bq25896 charger;
    /// Safe state of the power parts.
    power::PowerBoot boot;
    /// PWR_ALERT, an input pulled up by R11.
    platform_shell::IdfGpioPin alertPin;
    /// The fuel gauge.
    power::Max17048 gauge;
    /// The alert line of the charger and the gauge.
    power::PowerAlert alert;
};

/// The EEPROM of the identifier, with the time it waits with.
// uses-cert: stamp GOLD 1084-6F91-5834-9E23
struct MemorySide {
    /// Builds the EEPROM over the bus.
    explicit MemorySide(platform::II2cBus& bus);
    /// Time of the EEPROM waits.
    storage_shell::IdfClock clock;
    /// Gives the processor away while the EEPROM writes.
    storage_shell::IdfYield yield;
    /// The EEPROM U1.
    storage::Eeprom24 eeprom;
};

/// The platform: the analog power switch and pins, the gate over them, the
/// I2C bus, the charger and the EEPROM. Built without any I/O.
// uses-cert: stamp GOLD AAD4-2A2B-B715-BAB3
struct PlatformSide {
    /// Builds the platform pieces in dependency order.
    PlatformSide();
    /// ENABLE_ANALOG.
    platform_shell::IdfGpioPin enable;
    /// The analog power switch.
    platform::PowerRails rails;
    /// The analog pins.
    AnalogPinSet analog;
    /// The gate of the analog domain.
    platform::AnalogGate gate;
    /// The I2C bus.
    BusSide bus;
    /// Charger and power boot.
    ChargeSide charge;
    /// EEPROM of the identifier.
    MemorySide memory;
};

}  // namespace firmware
