// uses-cert: stamp-file GOLD DEEF-10C9-2917-EA42
/// @file
/// Expected values of the ADAU1452 host tests, kept here so that the test
/// sources hold no number.
#pragma once

#include <array>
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


/// Safeload inputs: a parameter address and words that tell slots apart.
constexpr std::uint16_t kSafeloadParameter = 0x0123;
constexpr std::array<std::int32_t, 6> kSafeloadWords6{11, -12, 13, -14, 15, 16};
constexpr std::size_t kThreeWords = 3;

/// Cell values and their big-endian bytes.
constexpr std::int32_t kPositiveCell = 0x12345678;
constexpr std::array<std::uint8_t, 4> kPositiveCellBytes{
    0x12, 0x34, 0x56, 0x78};
constexpr std::int32_t kMinusOneCell = -1;
constexpr std::array<std::uint8_t, 4> kMinusOneCellBytes{
    0xFF, 0xFF, 0xFF, 0xFF};
constexpr std::int32_t kUnityCell = 0x01000000;
constexpr std::array<std::uint8_t, 4> kUnityCellBytes{0x01, 0x00, 0x00, 0x00};
/// Signed 8.24 words of SigmaStudio cells, repeated on purpose.
constexpr std::int32_t kOneFixed = 0x01000000;
constexpr std::int32_t kMinusOneFixed =
    static_cast<std::int32_t>(0xFF000000U);
constexpr std::int32_t kHalfFixed = 0x00800000;

/// Linear values and gains given to the conversions.
constexpr double kUnity = 1.0;
constexpr double kMinusUnity = -1.0;
constexpr double kUnityGainDb = 0.0;
constexpr double kHalfGainDb = -6.0206;
constexpr double kFarAboveRange = 200.0;
constexpr double kFarBelowRange = -200.0;
constexpr double kMaxAcceptedGainDb = 12.0;
constexpr double kAboveMaxGainDb = 12.01;
constexpr double kVeryLowGainDb = -200.0;

/// Values inside the range, for the round trip.
constexpr std::array<double, 5> kRoundTripValues{
    0.1, -0.3333, 3.981, 127.5, -128.0};

/// Accepted error of a converted gain, in LSB, and of a round trip.
constexpr std::int32_t kGainToleranceLsb = 4;
constexpr double kOneLsb = 0x1p-24;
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
