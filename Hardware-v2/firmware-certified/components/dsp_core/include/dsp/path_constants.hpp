// uses-cert: stamp-file GOLD E499-3BD7-473A-46FB
/// @file
/// Ranges and cells of the image and path commands. Values only: no function
/// lives here.
#pragma once

#include <array>
#include <chrono>
#include <cstdint>

#include "dsp/cell_map_paths_constants.hpp"
#include "dsp/cell_map_v6_paths_constants.hpp"

namespace dsp {

/// A closed range of a value.
// uses-cert: stamp GOLD 9FD3-3809-84E2-2B9C
struct ValueRange {
    /// Lowest value accepted.
    double lowest;
    /// Highest value accepted.
    double highest;
};

constexpr ValueRange kBalanceRange{-1, 1};
constexpr ValueRange kWidthRange{0, 1.5};
constexpr ValueRange kTrimRangeDb{-24, 12};
constexpr ValueRange kDuckRangeDb{-40, 0};

/// How far the programme goes down while the beep sounds: as far as the duck
/// goes.
constexpr double kBeepDuckDb = kDuckRangeDb.lowest;

/// Longest TOSLINK delay the program holds: 7200 samples.
constexpr std::chrono::milliseconds kToslinkDelayMax{150};

/// Samples in a millisecond at the 48 kHz of the program.
constexpr std::int32_t kSamplesPerMs = 48;

/// Level of the test tone the project builder states.
constexpr double kTestToneDb = -20;

/// Cells of each trimmed input, in the order of TrimInput.
constexpr std::array<std::array<CellAddress, 2>, 3> kTrimCells{{
    {kCellTrimRadioLeft, kCellTrimRadioRight},
    {kCellTrimBluetoothLeft, kCellTrimBluetoothRight},
    {kCellTrimEsp32Left, kCellTrimEsp32Right},
}};

}  // namespace dsp
