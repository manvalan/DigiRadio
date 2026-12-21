// uses-cert: stamp-file GOLD 2271-A095-7600-6C02
/// @file
/// Expected values of the ADAU1452 host tests, kept here so that the test
/// sources hold no number.
#pragma once

#include <cstddef>
#include <cstdint>

namespace dsp::test {

/// Header bytes expected for a write to PLL_CTRL0 (0xF000).
constexpr std::uint8_t kWritePllFirst = 0x00;
constexpr std::uint8_t kPllHigh = 0xF0;
constexpr std::uint8_t kPllLow = 0x00;
constexpr std::uint16_t kPllCtrl0Address = 0xF000;

/// First byte of a read at chip address 0 (R/W bit set).
constexpr std::uint8_t kReadFirst = 0x01;

/// Address with every byte distinct, to catch a swapped byte order.
constexpr std::uint16_t kDistinctAddress = 0x1234;
constexpr std::uint8_t kDistinctHigh = 0x12;
constexpr std::uint8_t kDistinctLow = 0x34;

/// Extremes of the 16-bit address space.
constexpr std::uint16_t kLowestAddress = 0x0000;
constexpr std::uint16_t kHighestAddress = 0xFFFF;
constexpr std::uint8_t kFullByte = 0xFF;

/// Values from data sheet Rev. D, repeated as literals on purpose.
constexpr std::uint16_t kPllEnableAddress = 0xF003;
constexpr std::uint16_t kHibernateAddress = 0xF400;
constexpr std::uint16_t kStartCoreAddress = 0xF402;
constexpr std::uint16_t kCoreStatusAddress = 0xF405;
constexpr std::uint16_t kPanicFlagAddress = 0xF427;
constexpr std::uint16_t kPanicCodeAddress = 0xF428;
constexpr std::uint16_t kSoftResetAddress = 0xF890;
constexpr std::uint16_t kSerialByte50Address = 0xF214;
constexpr std::uint16_t kProgramFirstAddress = 0xC000;
constexpr std::uint16_t kProgramEndAddress = 0xE000;
constexpr std::uint16_t kSafeloadDataAddress = 0x6000;
constexpr std::uint16_t kSafeloadTargetAddress = 0x6005;
constexpr std::uint16_t kSafeloadCountAddress = 0x6006;
constexpr std::uint16_t kPllLocked = 0x0060;
constexpr std::uint16_t kCoreRunning = 0x0001;
constexpr std::size_t kSafeloadWords = 5;
constexpr std::size_t kBlockMaxBytes = 4080;
constexpr std::size_t kHeaderSize = 3;

/// What a silent chip reads, and a value near the locked one.
constexpr std::uint16_t kSilentLow = 0x0000;
constexpr std::uint16_t kSilentHigh = 0xFFFF;
constexpr std::uint16_t kNearLocked = 0x0061;
constexpr std::uint16_t kOtherHealthy = 0x1234;

/// Waits of the SPI-mode boot, in milliseconds (Table 27: lock 10.666 ms).
constexpr std::uint32_t kResetLowWaitMs = 10;
constexpr std::uint32_t kLockWaitMs = 11;
constexpr std::size_t kToggleWrites = 3;

/// A 16-bit value with distinct bytes, to catch a swapped byte order.
constexpr std::uint16_t kDistinctValue = 0xA55A;
constexpr std::uint8_t kDistinctValueHigh = 0xA5;
constexpr std::uint8_t kDistinctValueLow = 0x5A;

/// Ordinals of the bus call that a test makes fail.
constexpr std::size_t kFirstCall = 1;
constexpr std::size_t kSecondCall = 2;
constexpr std::size_t kThirdCall = 3;

/// A core status that is neither silent nor "running".
constexpr std::uint16_t kStoppedCore = 0x0002;

}  // namespace dsp::test
