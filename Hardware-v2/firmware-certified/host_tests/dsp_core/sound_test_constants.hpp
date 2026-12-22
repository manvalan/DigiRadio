// uses-cert: stamp-file GOLD D62E-F65B-1ACB-5FE1
/// @file
/// Expected cells and words of the sound and path commands, repeated as
/// literals on purpose.
#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>

namespace dsp::test {

/// Bluetooth output mute cells of program v5.
constexpr std::uint16_t kOutputMuteLeftCell = 1202;
constexpr std::uint16_t kOutputMuteRightCell = 1174;

/// Spread level and alpha cells, with their compiled words.
constexpr std::uint16_t kSpreadCell = 1010;
constexpr std::uint16_t kSpreadAlphaCell = 1011;
constexpr std::int32_t kSpreadShippedWord = 0x001018C9;
constexpr std::int32_t kSpreadAlphaShippedWord = 0x0004F118;
constexpr std::int32_t kSpreadHalfWord = 527461;

/// Bass boost cells of the left and right channel.
constexpr std::uint16_t kBassFilterLeftCell = 1072;
constexpr std::uint16_t kBassTableLeftCell = 1081;
constexpr std::uint16_t kBassTableLastCell = 1120;
constexpr std::uint16_t kBassTableRightCell = 1027;
constexpr std::int32_t kBassTableShippedFirst = 0x00817DBA;
constexpr std::int32_t kBassTableShippedLast = 0x00D43286;
constexpr std::int32_t kBassFilterB0Word = 0x000002C8;
constexpr std::size_t kBassTableWordCount = 40;

/// Bass enhancer cells and words.
constexpr std::uint16_t kEnhancerSwitchCell = 24813;
constexpr std::uint16_t kEnhancerIntensityCell = 24802;
constexpr std::int32_t kEnhancerCompiledIntensity = 0x014CCCCD;
constexpr std::int32_t kEnhancerDoubleIntensity = 0x0299999A;

/// Levels given to the commands.
constexpr int kLevelNone = 0;
constexpr int kLevelHalf = 50;
constexpr int kLevelFull = 100;
constexpr int kLevelOver = 101;
constexpr int kLevelUnder = -1;
constexpr int kIntensityDouble = 200;
constexpr int kIntensityOver = 201;

/// Calls on the log after which the next bus call is inside the table.
constexpr std::size_t kWritesBeforeTable = 40;

/// Matrix cells: LL, LR, RL, RR.
constexpr std::array<std::uint16_t, 4> kMatrixCells{1126, 1127, 1128, 1129};
/// Bus writes of one safeload of four words.
constexpr std::size_t kWritesOfFourWords = 6;

/// Trim, duck, test and delay cells.
constexpr std::uint16_t kTrimRadioLeftCell = 1347;
constexpr std::uint16_t kTrimBtLeftCell = 1345;
constexpr std::uint16_t kTrimBtRightCell = 1344;
constexpr std::uint16_t kDuckLeftCell = 1139;
constexpr std::uint16_t kDuckRightCell = 1131;
constexpr std::uint16_t kTestSelectCell = 1351;
constexpr std::uint16_t kToneGainCell = 32;
constexpr std::uint16_t kNoiseSwitchCell = 1211;
constexpr std::uint16_t kDelayLeftCell = 1183;
constexpr std::uint16_t kDelayRightCell = 1155;

/// Values just outside the ranges.
constexpr double kBalanceOver = 1.01;
constexpr double kWidthOver = 1.51;
constexpr double kTrimOver = 12.1;
constexpr double kTrimUnder = -24.1;
constexpr double kDuckOver = 0.1;
constexpr double kDuckUnder = -40.1;
constexpr std::chrono::milliseconds kDelayOver{151};
constexpr std::chrono::milliseconds kDelayLongest{150};
constexpr std::int32_t kDelayLongestSamples = 7200;

/// Accepted error of the word of -6.0206 dB.
constexpr std::int32_t kHalfTolerance = 64;

}  // namespace dsp::test
