// uses-cert: stamp-file GOLD D4CA-CF60-F949-600D
/// @file
/// Ranges and switch words of the sound commands. Values only: no function
/// lives here.
#pragma once

#include <array>
#include <cstddef>

#include "dsp/cell_map_bass_boost_constants.hpp"
#include "dsp/cell_map_dynamics_constants.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/param_word.hpp"

namespace dsp {

/// Level of an enhancement as the program is compiled.
constexpr int kEnhanceFull = 100;

/// Strongest bass enhancer: twice the compiled intensity.
constexpr int kBassIntensityMax = 200;

/// Words of the bass enhancer switch. The export compiles the block with
/// Bypass_ON=False and gives its cell 1.0, so 1.0 runs the enhancer and 0
/// bypasses it. The dsp README says the opposite and the SigmaStudio+ page
/// states no polarity: to be heard on the board.
constexpr ParamWord kBassEnhancerRunning = kShippedBassEnhancerSwitch;
constexpr ParamWord kBassEnhancerBypassed{0};

/// Words of the bass boost filter and of its curve.
constexpr std::size_t kBassFilterWords = kShippedBassFilterLeft.size();
constexpr std::size_t kBassTableWords = kShippedBassTableLeft.size();

/// 1.0: the first coefficient of a flat filter and every gain of a flat
/// curve.
constexpr ParamWord kFilterUnity{1 << kFixedFractionBits};

/// Cells and compiled words of one channel of the bass boost.
// uses-cert: stamp GOLD A71D-8821-0FBC-0832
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
