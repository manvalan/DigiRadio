// uses-cert: stamp-file GOLD 793D-0AE8-6CD8-090D
/// @file
/// The platform groups of the board: the analog power switch and pins, the
/// gate over them, the I2C bus, the charger and the EEPROM.
#pragma once

#include <array>
#include <optional>

#include "core/restart_pending.hpp"
#include "composition/late_i2c_bus.hpp"
#include "platform/analog_gate.hpp"
#include "platform/analog_pin_bank.hpp"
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
#include "power_shell/idf_core_temperature.hpp"
#include "storage/eeprom24.hpp"
#include "storage_shell/idf_clock.hpp"
#include "storage_shell/idf_yield.hpp"

namespace firmware {

/// The I2C bus as ESP-IDF opened it, or the error of the open. Built only
/// by the start step that opens the bus, never with the board.
// uses-cert: stamp GOLD 6266-A31D-E38F-1311
struct OpenedI2cBus {
    /// Opens the bus on the board pins.
    explicit OpenedI2cBus(const platform_shell::I2cBusPins& pins);
    /// The bus, or why it did not open.
    platform::PlatformResult<platform_shell::IdfI2cBus> result;
};

/// The I2C bus of the board: the drivers are built over the late bus, which
/// the start attaches to the real one once it is open.
// uses-cert: stamp GOLD DFF4-39DE-8493-9F68
struct BusSide {
    /// What the drivers use.
    composition::LateI2cBus late;
    /// The real bus, opened by the start.
    std::optional<OpenedI2cBus> opened;
};

/// The charger and the power boot that leaves the analog domain off and
/// the charge configured and off, with the gauge and the alert line.
// uses-cert: stamp GOLD 2DD5-2018-F686-12CF
struct ChargeSide {
    /// Builds the charger over the bus and the boot over the gate.
    ChargeSide(platform::AnalogGate& gate, platform::II2cBus& bus);
    /// The charger.
    power::Bq25896 charger;
    /// The charge current the boot and the charge keeper ask for.
    power::ChargeLimit limit;
    /// Safe state of the power parts.
    power::PowerBoot boot;
    /// PWR_ALERT, an input pulled up by R11.
    platform_shell::IdfGpioPin alertPin;
    /// The fuel gauge.
    power::Max17048 gauge;
    /// The alert line of the charger and the gauge.
    power::PowerAlert alert;
    /// The die sensor that stands in for the cell temperature.
    power_shell::IdfCoreTemperature dieTemperature;
};

/// The EEPROM of the identifier, with the time it waits with.
// uses-cert: stamp GOLD ED50-1B2D-23B6-78BA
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
// uses-cert: stamp GOLD 3F5F-C61B-48A4-236D
struct PlatformSide {
    /// Builds the platform pieces in dependency order; the view of a pending
    /// restart outlives them.
    explicit PlatformSide(const core::IRestartPending& restart);
    /// ENABLE_ANALOG.
    platform_shell::IdfGpioPin enable;
    /// The analog power switch.
    platform::PowerRails rails;
    /// The analog pins, from which the drivers take their own.
    platform::AnalogPinBank<platform_shell::IdfGpioPin> analog;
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
