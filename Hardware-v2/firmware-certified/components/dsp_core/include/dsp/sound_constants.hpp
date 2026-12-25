// uses-cert: stamp-file GOLD 8C60-5CB6-4F13-53A3
/// @file
/// Ranges and switch words of the sound commands. Values only: no function
/// lives here.
#pragma once

#include <array>
#include <cstddef>

#include "dsp/cell_map_bass_boost_constants.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/param_word.hpp"

namespace dsp {

/// Level of an enhancement as the program is compiled.
constexpr int kEnhanceFull = 100;

/// Words of the bass boost filter and of its curve.
constexpr std::size_t kBassFilterWords = kShippedBassFilterLeft.size();
constexpr std::size_t kBassTableWords = kShippedBassTableLeft.size();

/// 1.0: the first coefficient of a flat filter and every gain of a flat
/// curve.
constexpr ParamWord kFilterUnity{1 << kFixedFractionBits};

/// Cells and compiled words of one channel of the bass boost.
// uses-cert: stamp GOLD 6D28-C7D1-E908-A089
struct BassChannel {
    /// First filter cell.
    CellAddress filter;
    /// Compiled filter, B0 first.
    std::array<ParamWord, kBassFilterWords> filterWords;
    /// First cell of the curve.
    CellAddress table;
    /// Compiled curve.
    std::array<ParamWord, kBassTableWords> tableWords;
};

constexpr BassChannel kBassLeft{kCellBassFilterLeft, kShippedBassFilterLeft,
    kCellBassTableLeft, kShippedBassTableLeft};
constexpr BassChannel kBassRight{kCellBassFilterRight,
    kShippedBassFilterRight, kCellBassTableRight, kShippedBassTableRight};

}  // namespace dsp
