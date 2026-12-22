// uses-cert: stamp-file GOLD 0E0F-782D-A2C8-8135
/// @file
/// Ranges and cells of the image and path commands. Values only: no function
/// lives here.
#pragma once

#include <array>
#include <chrono>
#include <cstdint>

#include "dsp/cell_map_paths_constants.hpp"

namespace dsp {

/// A closed range of a value.
// uses-cert: stamp GOLD D401-D03D-044E-2605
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
