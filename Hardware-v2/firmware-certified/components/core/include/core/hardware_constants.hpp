// uses-cert: stamp-file GOLD 6AB7-8816-5A06-DFA4
/// @file
/// Numbers fixed by the chip and by the buses it drives.
#pragma once

#include <array>
#include <cstdint>

namespace core {

// GPIO of the ESP32-S31. Source: ESP32-S31 datasheet v0.6, §4.1.4.1, p.47:
// "GPIO0 - GPIO28, GPIO30 - GPIO40, GPIO42 - GPIO61".

/// Highest GPIO number of the chip.
constexpr std::uint8_t kMaxGpioNumber = 61;

/// Numbers up to the highest one that name no pin.
constexpr std::array<std::uint8_t, 2> kAbsentGpioNumbers{29, 41};

// 7 bit I2C addresses. Source: NXP UM10204 Rev. 7.0, §3.1.12, Table 4,
// p.16: the groups 0000XXX and 1111XXX are reserved.

/// Lowest address a device may answer to.
constexpr std::uint8_t kMinI2cAddress = 0x08;

/// Highest address a device may answer to.
constexpr std::uint8_t kMaxI2cAddress = 0x77;

}  // namespace core
