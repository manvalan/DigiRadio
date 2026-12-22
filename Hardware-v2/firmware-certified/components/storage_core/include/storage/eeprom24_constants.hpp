// uses-cert: stamp-file GOLD 8A57-D4A5-5E76-41C1
/// @file
/// Geometry and wait bounds of the 24AA025E64 I2C EEPROM (Microchip
/// datasheet). This file holds values only.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "platform/bus_constants.hpp"

namespace storage {

/// Bytes of the device.
inline constexpr std::size_t kEepromBytes = 256;

/// Bytes of one write page. A write must not cross a page boundary.
inline constexpr std::size_t kEepromPageBytes = 16;

/// Pages of the device.
inline constexpr std::size_t kEepromPages = kEepromBytes / kEepromPageBytes;

/// Bytes from address 0 that can be written. The upper half is write
/// protected by the factory.
inline constexpr std::size_t kEepromWritableBytes = 128;

/// Word address of the factory programmed EUI-64.
inline constexpr std::uint8_t kEepromEuiAddress = 0xF8;

/// Time limit of one I2C transfer or probe.
inline constexpr platform::I2cTimeout kEepromTransferTimeout =
    platform::I2cTimeout::fixed(core::Delay<core::ms>{10});

/// Longest wait for the write cycle. The datasheet maximum (tWC) is 5 ms;
/// the bound is twice that to leave room for the clock resolution.
inline constexpr std::uint32_t kEepromWriteTimeoutMs = 10;

/// Time given to the scheduler between two acknowledge polls.
inline constexpr std::uint32_t kEepromAckPollMs = 1;

}  // namespace storage
