// uses-cert: stamp-file GOLD A00D-6F72-B9B5-4BBC
/// @file
/// Pin numbers, bus addresses and probe limits of the DigiRadio v2 board.
/// This file holds values only, so that every number has one name.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace platform {

// Analog section power enable and the SPI bus shared by the radio chips.

/// GPIO that enables the analog section of the board.
constexpr std::uint8_t kPinEnableAnalog = 19;
/// GPIO of the SPI clock.
constexpr std::uint8_t kPinSpiSclk = 1;
/// GPIO of the SPI data line toward the chips.
constexpr std::uint8_t kPinSpiMosi = 2;
/// GPIO of the SPI data line from the chips.
constexpr std::uint8_t kPinSpiMiso = 3;

// Si4684 radio tuner control lines.

/// GPIO of the chip select of the Si4684 tuner.
constexpr std::uint8_t kPinSi4684Cs = 21;
/// GPIO of the reset line of the Si4684 tuner.
constexpr std::uint8_t kPinSi4684Rstb = 15;
/// GPIO of the interrupt line of the Si4684 tuner.
constexpr std::uint8_t kPinSi4684Intb = 16;
/// GPIO that selects the boot mode of the Si4684 tuner.
constexpr std::uint8_t kPinSi4684Smode = 17;

// ADAU audio codec control lines.

/// GPIO of the chip select of the ADAU codec.
constexpr std::uint8_t kPinAdauCs = 20;
/// GPIO of the reset line of the ADAU codec.
constexpr std::uint8_t kPinAdauReset = 14;
/// GPIO that selects the self-boot mode of the ADAU codec.
constexpr std::uint8_t kPinAdauSelfBoot = 22;

// I2C bus and the power-management devices on it.

/// GPIO of the I2C clock.
constexpr std::uint8_t kPinI2cScl = 50;
/// GPIO of the I2C data line.
constexpr std::uint8_t kPinI2cSda = 51;
/// GPIO that the power-management devices pull to signal an alert.
constexpr std::uint8_t kPinPowerAlert = 7;

// I2S audio bus.

/// GPIO of the I2S bit clock.
constexpr std::uint8_t kPinI2sBclk = 46;
/// GPIO of the I2S word select.
constexpr std::uint8_t kPinI2sWs = 47;
/// GPIO of the I2S data toward the codec.
constexpr std::uint8_t kPinI2sDout = 48;
/// GPIO of the I2S data from the codec.
constexpr std::uint8_t kPinI2sDin = 42;

// Bluetooth module control lines and UART.

/// GPIO of the UART receive line to the Bluetooth module.
constexpr std::uint8_t kPinBtUartRx = 10;
/// GPIO of the UART transmit line to the Bluetooth module.
constexpr std::uint8_t kPinBtUartTx = 11;
/// GPIO of the system control line of the Bluetooth module.
constexpr std::uint8_t kPinBtSysCtrl = 12;
/// GPIO of the reset line of the Bluetooth module.
constexpr std::uint8_t kPinBtReset = 13;

// External flash.

/// GPIO of the chip select of the external flash.
constexpr std::uint8_t kPinExtFlashCs = 52;
/// GPIO of the clock of the external flash.
constexpr std::uint8_t kPinExtFlashSclk = 53;
/// GPIO of the data line toward the external flash.
constexpr std::uint8_t kPinExtFlashMosi = 54;
/// GPIO of the data line from the external flash.
constexpr std::uint8_t kPinExtFlashMiso = 55;

// User input.

/// GPIO of the BOOT button, read during the recovery window.
constexpr std::uint8_t kPinBootButton = 61;

// I2C device addresses on the board.

/// 7-bit I2C address of the EEPROM.
constexpr std::uint8_t kAddrEeprom = 0x50;
/// 7-bit I2C address of the MAX17048 fuel gauge.
constexpr std::uint8_t kAddrMax17048 = 0x36;
/// 7-bit I2C address of the BQ25896 charger.
constexpr std::uint8_t kAddrBq25896 = 0x6B;

// Pin probe: the pins a maintenance probe may drive, and its time limits.
// The enable and BOOT pins are left out so that a probe cannot cut the
// analog section or the recovery button.

/// Pins a probe may drive, in ascending order.
inline constexpr std::array<std::uint8_t, 26> kProbeAllowedPins{
    1,  2,  3,  7,  10, 11, 12, 13, 14, 15, 16, 17, 20, 21,
    22, 37, 42, 46, 47, 48, 50, 51, 52, 53, 54, 55};

/// Shortest time, in seconds, that one probe may last.
constexpr std::uint32_t kProbeMinSeconds = 1;

/// Longest time, in seconds, that one probe may last.
constexpr std::uint32_t kProbeMaxSeconds = 300;

// Analog power domain: the pins wired to the chips it powers, and its
// settle time.

/// Milliseconds after ENABLE_ANALOG goes high before the analog pins may be
/// driven.
constexpr std::uint32_t kAnalogSettleMs = 100;

/// Elapsed time, in milliseconds, from which a difference of two clock
/// readings means the later one was taken before power-on: half the range
/// of the 32-bit clock.
constexpr std::uint32_t kAnalogBeforePowerOnMs = 0x80000000U;

/// Number of ESP32 pins the schematic wires to the analog domain.
constexpr std::size_t kAnalogDomainPinCount = 18;

/// ESP32 pins wired to the analog domain. They must float while it is off.
inline constexpr std::array<std::uint8_t, 18> kAnalogDomainPins{
    kPinSpiSclk,      kPinSpiMosi,    kPinSpiMiso,      kPinBtUartRx,
    kPinBtUartTx,     kPinBtSysCtrl,  kPinBtReset,      kPinAdauReset,
    kPinSi4684Rstb,   kPinSi4684Intb, kPinSi4684Smode,  kPinAdauCs,
    kPinSi4684Cs,     kPinAdauSelfBoot, kPinI2sDin,     kPinI2sBclk,
    kPinI2sWs,        kPinI2sDout};

}  // namespace platform
