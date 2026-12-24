// uses-cert: stamp-file GOLD AB72-02A9-7E87-3745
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

/// Core status register. Its low bits tell the state of the core.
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

/// Safeload word-count register, written last: it triggers the transfer on
/// the next frame. There is one, for targets in DM0 and in DM1 alike (Table
/// 62); the board still has to confirm it for DM1 (micro-step 5.7b).
constexpr std::uint16_t kSafeloadCount = 0x6006;

/// Words one safeload can carry.
constexpr std::size_t kSafeloadMaxWords = 5;

/// Writes of the longest safeload: its words, the target and the count.
constexpr std::size_t kSafeloadMaxWrites = kSafeloadMaxWords + 2;

/// Bytes of one parameter cell.
constexpr std::size_t kCellBytes = 4;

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

/// Value of a parameter cell read from a floating MISO line: all bits set.
constexpr std::int32_t kFloatingCellWord = -1;

/// Core status word of a core seen in the running state.
constexpr std::uint16_t kCoreRunningValue = 0x0001;

// The states of a running core, as the legacy driver reads them on the same
// board: firmware/components/adau1452/src/Adau1452Driver.cpp, lines 154-159
// (coreIsRunning).

/// Bits of CORE_STATUS that hold the state of the core.
constexpr std::uint16_t kCoreStateMask = 0x0007;

/// State of a core that is running.
constexpr std::uint16_t kCoreStateRunning = 1;

/// State of a core sleeping between two samples.
constexpr std::uint16_t kCoreStateSleeping = 3;

/// State of a core stalled briefly.
constexpr std::uint16_t kCoreStateStalled = 4;

/// Longest time the start waits for the core to be seen running: the board
/// reference waits for it, as the core can start after the download ends.
constexpr std::uint32_t kCoreStatusWindowMs = 100;

/// Time between two reads of CORE_STATUS within that window.
constexpr std::uint32_t kCoreStatusPollMs = 1;

/// Wait after a write to HIBERNATE or START_CORE, before the chip is used
/// again: same legacy file, lines 405-411.
constexpr std::uint32_t kCoreRegisterSettleMs = 1;

/// Chip address on the SPI slave port: ADDR0 and ADDR1 low (Table 36).
constexpr std::uint8_t kChipAddress = 0;

/// Value of the R/W bit for a read (Table 36).
constexpr std::uint8_t kReadBit = 1;

/// Bytes of the header: chip address and R/W byte, then the 16-bit address.
constexpr std::size_t kHeaderBytes = 3;

/// Bytes of the longest transfer: the header and one largest block.
constexpr std::size_t kFrameMaxBytes = kHeaderBytes + kBlockMaxBytes;

/// Bits in a byte.
constexpr unsigned kByteBits = 8;

/// Mask of the low byte of a word.
constexpr std::uint16_t kByteMask = 0xFF;

/// Fraction bits of the signed 8.24 format of the parameter cells
/// (SIGMASTUDIOTYPE_8_24): 1.0 is 0x01000000.
constexpr int kFixedFractionBits = 24;

/// Base of the decibel to linear conversion.
constexpr double kDbBase = 10.0;

/// Decibels per decade of amplitude: linear = base^(dB / divisor).
constexpr double kDbDivisor = 20.0;

/// Highest gain accepted for a parameter cell, in dB.
constexpr double kMaxGainDb = 12.0;
/// Bytes of a 16-bit register.
constexpr std::size_t kRegisterBytes = 2;

/// Time the reset line is held low at the start.
constexpr std::uint32_t kResetLowMs = 10;

/// Wait after the reset is released, before the port is used: the PLL lock
/// takes at most 10.666 ms (data sheet Table 27).
constexpr std::uint32_t kPllLockWaitMs = 11;

/// Dummy writes after reset. Each pulses the slave select once; three pulses
/// put the slave port in SPI mode (data sheet, SPI slave port section).
constexpr std::size_t kSpiToggleWrites = 3;


/// First address of the register space; below it lies the memory.
constexpr std::uint16_t kRegisterSpaceFirst = 0xF000;

/// Bytes of one word of data or program memory.
constexpr std::size_t kMemoryWordBytes = 4;

/// Wait put in place of every delay of the program export, whose count has no
/// documented unit. Chosen on the safe side: it covers the longest PLL lock,
/// 10.666 ms (data sheet Table 27).
constexpr std::uint32_t kExportDelayWaitMs = 11;

}  // namespace dsp
