// uses-cert: stamp-file GOLD C01F-880A-B255-57B3
/// @file
/// Register addresses, memory zones and limits of the ADAU1452 (data sheet
/// Rev. D). Values only: no function lives here.
#pragma once

#include <cstddef>
#include <cstdint>

namespace dsp {

/// PLL control register (feedback divider). Its value proves only that the
/// SPI port answers, never that the PLL is locked: see kRegPllLock.
constexpr std::uint16_t kRegPllCtrl0 = 0xF000;

/// PLL enable register, written during the start sequence (Table 27).
constexpr std::uint16_t kRegPllEnable = 0xF003;

/// PLL lock register: bit 0 is set once the PLL has locked (Table 27).
constexpr std::uint16_t kRegPllLock = 0xF004;

/// Serial port clock mode register (SERIAL_BYTE_5_0). The per-board option
/// "ESP32 I2S off" makes output port 1 a slave through it.
constexpr std::uint16_t kRegSerialByte50 = 0xF214;

/// Hibernate register, cleared before the core starts.
constexpr std::uint16_t kRegHibernate = 0xF400;

/// Start-core register.
constexpr std::uint16_t kRegStartCore = 0xF402;

/// Core status register. It reads kCoreRunningValue while the core runs.
constexpr std::uint16_t kRegCoreStatus = 0xF405;

/// Panic flag; non-zero means the core stopped on an error.
constexpr std::uint16_t kRegPanicFlag = 0xF427;

/// Panic code, meaningful only when the panic flag is set.
constexpr std::uint16_t kRegPanicCode = 0xF428;

/// Soft reset register.
constexpr std::uint16_t kRegSoftReset = 0xF890;

/// First word of program memory, where the SigmaStudio export writes it.
constexpr std::uint16_t kProgramFirst = 0xC000;

/// First address after program memory (8192 words).
constexpr std::uint16_t kProgramEnd = 0xE000;

/// First of the five safeload data registers (Table 62).
constexpr std::uint16_t kSafeloadData = 0x6000;

/// Safeload target-address register (Table 62).
constexpr std::uint16_t kSafeloadTarget = 0x6005;

/// Safeload word-count register, written last: it triggers the transfer.
constexpr std::uint16_t kSafeloadCount = 0x6006;

/// Words one safeload can carry.
constexpr std::size_t kSafeloadMaxWords = 5;

/// Largest block of one SPI write: under the bus limit and a multiple of
/// every word size (2, 4 and 5 bytes).
constexpr std::size_t kBlockMaxBytes = 4080;

/// PLL_CTRL0 power-on value: feedback divider 96 (data sheet Rev. D,
/// Table 21). A live chip reads it with the PLL locked or not, so it is
/// never used as a lock check.
constexpr std::uint16_t kPllCtrl0PowerOn = 0x0060;

/// PLL_LOCK value of a locked PLL: bit 0 set, reserved bits clear. 0x0000 is
/// "not locked"; any other value is an implausible read.
constexpr std::uint16_t kPllLockedFlag = 0x0001;

/// Value of a 16-bit read from a chip in reset, unpowered or absent.
constexpr std::uint16_t kSilentLowValue = 0x0000;

/// Value of a 16-bit read from a floating MISO line.
constexpr std::uint16_t kSilentHighValue = 0xFFFF;

/// Core status value while the core runs.
constexpr std::uint16_t kCoreRunningValue = 0x0001;

/// Chip address on the SPI slave port: ADDR0 and ADDR1 low (Table 36).
constexpr std::uint8_t kChipAddress = 0;

/// Value of the R/W bit for a read (Table 36).
constexpr std::uint8_t kReadBit = 1;

/// Bytes of the header: chip address and R/W byte, then the 16-bit address.
constexpr std::size_t kHeaderBytes = 3;

/// Bits in a byte.
constexpr unsigned kByteBits = 8;

/// Mask of the low byte of a word.
constexpr std::uint16_t kByteMask = 0xFF;

}  // namespace dsp
