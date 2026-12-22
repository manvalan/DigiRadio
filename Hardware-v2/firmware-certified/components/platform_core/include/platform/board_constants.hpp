// uses-cert: stamp-file GOLD FC65-E8E9-E32F-C001
/// @file
/// Pin numbers, bus addresses and probe limits of the DigiRadio v2 board.
/// This file holds values only, so that every number has one name.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/gpio_number.hpp"
#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"

namespace platform {

// Analog section power enable and the SPI bus shared by the radio chips.

/// GPIO that enables the analog section of the board.
constexpr core::GpioNumber kPinEnableAnalog = core::GpioNumber::fixed(19);
/// GPIO of the SPI clock.
constexpr core::GpioNumber kPinSpiSclk = core::GpioNumber::fixed(1);
/// GPIO of the SPI data line toward the chips.
constexpr core::GpioNumber kPinSpiMosi = core::GpioNumber::fixed(2);
/// GPIO of the SPI data line from the chips.
constexpr core::GpioNumber kPinSpiMiso = core::GpioNumber::fixed(3);

// Si4684 radio tuner control lines.

/// GPIO of the chip select of the Si4684 tuner.
constexpr core::GpioNumber kPinSi4684Cs = core::GpioNumber::fixed(21);
/// GPIO of the reset line of the Si4684 tuner.
constexpr core::GpioNumber kPinSi4684Rstb = core::GpioNumber::fixed(15);
/// GPIO of the interrupt line of the Si4684 tuner.
constexpr core::GpioNumber kPinSi4684Intb = core::GpioNumber::fixed(16);
/// GPIO that selects the boot mode of the Si4684 tuner.
constexpr core::GpioNumber kPinSi4684Smode = core::GpioNumber::fixed(17);

// ADAU audio codec control lines.

/// GPIO of the chip select of the ADAU codec.
constexpr core::GpioNumber kPinAdauCs = core::GpioNumber::fixed(20);
/// GPIO of the reset line of the ADAU codec.
constexpr core::GpioNumber kPinAdauReset = core::GpioNumber::fixed(14);
/// GPIO that selects the self-boot mode of the ADAU codec.
constexpr core::GpioNumber kPinAdauSelfBoot = core::GpioNumber::fixed(22);

// I2C bus and the power-management devices on it.

/// GPIO of the I2C clock.
constexpr core::GpioNumber kPinI2cScl = core::GpioNumber::fixed(50);
/// GPIO of the I2C data line.
constexpr core::GpioNumber kPinI2cSda = core::GpioNumber::fixed(51);
/// GPIO that the power-management devices pull to signal an alert.
constexpr core::GpioNumber kPinPowerAlert = core::GpioNumber::fixed(7);

// I2S audio bus.

/// GPIO of the I2S bit clock.
constexpr core::GpioNumber kPinI2sBclk = core::GpioNumber::fixed(46);
/// GPIO of the I2S word select.
constexpr core::GpioNumber kPinI2sWs = core::GpioNumber::fixed(47);
/// GPIO of the I2S data toward the codec.
constexpr core::GpioNumber kPinI2sDout = core::GpioNumber::fixed(48);
/// GPIO of the I2S data from the codec.
constexpr core::GpioNumber kPinI2sDin = core::GpioNumber::fixed(42);

// Bluetooth module control lines and UART.

/// GPIO of the UART receive line to the Bluetooth module.
constexpr core::GpioNumber kPinBtUartRx = core::GpioNumber::fixed(10);
/// GPIO of the UART transmit line to the Bluetooth module.
constexpr core::GpioNumber kPinBtUartTx = core::GpioNumber::fixed(11);
/// GPIO of the system control line of the Bluetooth module.
constexpr core::GpioNumber kPinBtSysCtrl = core::GpioNumber::fixed(12);
/// GPIO of the reset line of the Bluetooth module.
constexpr core::GpioNumber kPinBtReset = core::GpioNumber::fixed(13);

// External flash.

/// GPIO of the chip select of the external flash.
constexpr core::GpioNumber kPinExtFlashCs = core::GpioNumber::fixed(52);
/// GPIO of the clock of the external flash.
constexpr core::GpioNumber kPinExtFlashSclk = core::GpioNumber::fixed(53);
/// GPIO of the data line toward the external flash.
constexpr core::GpioNumber kPinExtFlashMosi = core::GpioNumber::fixed(54);
/// GPIO of the data line from the external flash.
constexpr core::GpioNumber kPinExtFlashMiso = core::GpioNumber::fixed(55);

// User input.

/// GPIO of the BOOT button, read during the recovery window.
constexpr core::GpioNumber kPinBootButton = core::GpioNumber::fixed(61);

// I2C device addresses on the board.

/// 7-bit I2C address of the EEPROM.
constexpr core::I2cAddress kAddrEeprom =
    core::I2cAddress::fixed(core::Id<core::I2cAddressTag>{0x50});
/// 7-bit I2C address of the MAX17048 fuel gauge.
constexpr core::I2cAddress kAddrMax17048 =
    core::I2cAddress::fixed(core::Id<core::I2cAddressTag>{0x36});
/// 7-bit I2C address of the BQ25896 charger.
constexpr core::I2cAddress kAddrBq25896 =
    core::I2cAddress::fixed(core::Id<core::I2cAddressTag>{0x6B});

// Pin probe: the pins a maintenance probe may drive, and its time limits.
// The enable and BOOT pins are left out so that a probe cannot cut the
// analog section or the recovery button.

/// Pins a probe may drive, in ascending order.
inline constexpr std::array<core::GpioNumber, 26> kProbeAllowedPins{
    kPinSpiSclk, kPinSpiMosi, kPinSpiMiso, kPinPowerAlert, kPinBtUartRx,
    kPinBtUartTx, kPinBtSysCtrl, kPinBtReset, kPinAdauReset, kPinSi4684Rstb,
    kPinSi4684Intb, kPinSi4684Smode, kPinAdauCs, kPinSi4684Cs,
    kPinAdauSelfBoot, core::GpioNumber::fixed(37), kPinI2sDin, kPinI2sBclk,
    kPinI2sWs, kPinI2sDout, kPinI2cScl, kPinI2cSda, kPinExtFlashCs,
    kPinExtFlashSclk, kPinExtFlashMosi, kPinExtFlashMiso};

// Analog power domain: the pins wired to the chips it powers, and its
// settle time.

/// Time after ENABLE_ANALOG goes high before the analog pins may be driven.
constexpr core::Delay<core::ms> kAnalogSettle{100};

/// Elapsed time, in milliseconds, from which a difference of two clock
/// readings means the later one was taken before power-on: half the range
/// of the 32-bit clock.
constexpr std::uint32_t kAnalogBeforePowerOnMs = 0x80000000U;

/// Number of ESP32 pins the schematic wires to the analog domain.
constexpr std::size_t kAnalogDomainPinCount = 18;

/// ESP32 pins wired to the analog domain. They must float while it is off.
inline constexpr std::array<core::GpioNumber, 18> kAnalogDomainPins{
    kPinSpiSclk,      kPinSpiMosi,    kPinSpiMiso,      kPinBtUartRx,
    kPinBtUartTx,     kPinBtSysCtrl,  kPinBtReset,      kPinAdauReset,
    kPinSi4684Rstb,   kPinSi4684Intb, kPinSi4684Smode,  kPinAdauCs,
    kPinSi4684Cs,     kPinAdauSelfBoot, kPinI2sDin,     kPinI2sBclk,
    kPinI2sWs,        kPinI2sDout};

}  // namespace platform
