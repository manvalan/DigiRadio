// uses-cert: stamp-file GOLD E7EE-5B7E-B509-0BC8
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

/// The switch word the program image ships (1.0, the enhancer active).
constexpr std::array<std::uint8_t, 4> kEnhancerSwitchShippedBytes{
    0x01, 0x00, 0x00, 0x00};

/// Levels given to the commands.
constexpr int kLevelNone = 0;
constexpr int kLevelHalf = 50;
constexpr int kLevelFull = 100;
constexpr int kLevelOver = 101;
constexpr int kLevelUnder = -1;
constexpr int kIntensityDouble = 200;
constexpr int kIntensityOver = 201;

/// Transfers after the first tick that fall inside the bass table.
constexpr std::size_t kWritesBeforeTable = 40;

/// The transfer after the first tick that writes the TOSLINK delay: it
/// follows the look at the core and the six writes of the mute.
constexpr std::size_t kCallsBeforeDelayWrite = 8;

/// Transfers of one safeload of a pair of cells.
constexpr std::size_t kWritesOfStereo = 6;

/// The transfer that triggers the safeload of the source selector: the
/// third after the mute.
constexpr std::size_t kSelectorCountCall = 9;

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

/// First cell of each compressor table: left bands, then right bands.
constexpr std::array<std::uint16_t, 8> kCompressorTables{
    566, 620, 674, 728, 193, 247, 301, 355};
/// Places of the last curve point and of the word after it.
constexpr std::size_t kLastPoint = 52;
constexpr std::size_t kExtraWord = 53;

/// Words at the first, last and extra places of a table.
// uses-cert: stamp GOLD B096-94F3-6F08-F64F
struct CurveProbe {
    /// First point.
    std::int32_t first;
    /// Last point.
    std::int32_t last;
    /// The word after the points.
    std::int32_t extra;
};

/// The v1 curve (its 5.23 words doubled) and the flat tables of the export.
constexpr CurveProbe kFactoryProbe{0x0100CC36, 0x003FD12E, 0x00B504F3};
constexpr CurveProbe kBypassProbe{0x01000000, 0x01000000, 0x00B504F3};

/// Transfers before the end of a start-up that fall inside the curves.
constexpr std::size_t kCallsBeforeStartupEnd = 400;

/// Calls after the first tick that fall inside the curves.
constexpr std::size_t kCallsIntoTheCurves = 200;

}  // namespace dsp::test
