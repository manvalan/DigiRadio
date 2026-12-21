// uses-cert: stamp-file GOLD 24BC-FC7C-7A3F-451F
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

// OTA application slots. Source: partitions.csv, ota_0 and ota_1.

/// First slot.
constexpr std::uint8_t kMinSlotIndex = 0;

/// Last slot.
constexpr std::uint8_t kMaxSlotIndex = 1;

// TCP ports. Source: RFC 9293, §3.1: a 16 bit field; port 0 is reserved.

/// Lowest usable port.
constexpr std::uint16_t kMinTcpPort = 1;

/// Highest port.
constexpr std::uint16_t kMaxTcpPort = 65535;

// 2.4 GHz Wi-Fi channels. Source: ESP-IDF regulatory database,
// "country IT: (2400 - 2483.5 @ 40)", that is channels 1 to 13.

/// First channel.
constexpr std::uint8_t kMinWifiChannel = 1;

/// Last channel.
constexpr std::uint8_t kMaxWifiChannel = 13;

// Task priorities. Source: ESP-IDF v6.1.1 FreeRTOSConfig.h,
// configMAX_PRIORITIES = 25, valid 0..24; 0 is the idle priority.

/// Lowest priority of an application task.
constexpr std::uint8_t kMinTaskPriority = 1;

/// Highest priority.
constexpr std::uint8_t kMaxTaskPriority = 24;

// CPU cores. Source: ESP-IDF, SOC_CPU_CORES_NUM = 2 on the ESP32-S31.

/// First core.
constexpr std::uint8_t kMinCpuCore = 0;

/// Second core.
constexpr std::uint8_t kMaxCpuCore = 1;

}  // namespace core
