// uses-cert: stamp-file GOLD 3FAC-A1D1-B11C-A4E5
/// @file
/// Commands, status bits and wait bounds of the SPI NOR flashes. This file
/// holds values only.
#pragma once

#include <cstddef>
#include <cstdint>

#include "storage/write_plan_constants.hpp"

namespace storage {

/// Read Identification: answers the three JEDEC ID bytes.
inline constexpr std::uint8_t kOpReadJedecId = 0x9F;
/// Read Status Register 1.
inline constexpr std::uint8_t kOpReadStatus = 0x05;
/// Write Enable, needed before every program and erase.
inline constexpr std::uint8_t kOpWriteEnable = 0x06;
/// Page Program.
inline constexpr std::uint8_t kOpPageProgram = 0x02;
/// Erase of one 4 KB sector.
inline constexpr std::uint8_t kOpSectorErase = 0x20;
/// Read Data.
inline constexpr std::uint8_t kOpReadData = 0x03;

/// Bit of status register 1 that is set while a program or erase runs
/// (WIP, also named BUSY).
inline constexpr std::uint8_t kWipBit = 0x01;

/// Bit of status register 1 that is set once writing is enabled (WEL).
inline constexpr std::uint8_t kWelBit = 0x02;

/// Byte clocked out only to clock a reply byte in.
inline constexpr std::uint8_t kDummyByte = 0;

/// Bytes of a flash address, most significant first.
inline constexpr std::size_t kAddressBytes = 3;

/// Bytes of a command that carries an address: opcode and address.
inline constexpr std::size_t kCommandBytes = 1 + kAddressBytes;

/// Bits of one byte on the bus.
inline constexpr std::uint32_t kAddressByteBits = 8;

/// Longest wait for a page program. Research gap: a conservative bound
/// pending the confirmed datasheet maximum of every accepted part.
inline constexpr std::uint32_t kPageProgramTimeoutMs = 5;

/// Longest wait for a sector erase. Research gap: a conservative bound
/// pending the confirmed datasheet maximum of every accepted part.
inline constexpr std::uint32_t kSectorEraseTimeoutMs = 500;

/// Time given to the scheduler between two status reads.
inline constexpr std::uint32_t kStatusPollMs = 1;

/// Longest time that the driver may keep the processor without yielding.
inline constexpr std::uint32_t kMaxBusyLoopMs = 10;

}  // namespace storage
