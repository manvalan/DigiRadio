// uses-cert: stamp-file GOLD 4DED-FDE5-4C90-F345
/// @file
/// The 12 factory presets of the program (programma-dsp-v6.md, 4.d): names,
/// band shapes (3.3) and centres, the common Q and the gains. Values only: no
/// function lives here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/profile_ranges.hpp"
#include "core/quantity.hpp"
#include "dsp/eq_curve.hpp"

namespace dsp {

/// Factory presets.
constexpr std::size_t kFactoryPresetCount = 12;

/// Names, in the order of FactoryPreset.
constexpr std::array<std::string_view, kFactoryPresetCount>
    kFactoryPresetNames{"Neutral",    "Music", "Bass",  "Classical",
                        "Voice",      "Night", "Rock",  "Pop",
                        "Dance",      "Live",  "Large Hall",
                        "Jazz"};

/// ISO octave centres of the bands.
constexpr std::array<core::Frequency<core::Hz>, core::kEqStageCount>
    kFactoryCentres{core::Frequency<core::Hz>{31},
                    core::Frequency<core::Hz>{63},
                    core::Frequency<core::Hz>{125},
                    core::Frequency<core::Hz>{250},
                    core::Frequency<core::Hz>{500},
                    core::Frequency<core::Hz>{1000},
                    core::Frequency<core::Hz>{2000},
                    core::Frequency<core::Hz>{4000},
                    core::Frequency<core::Hz>{8000},
                    core::Frequency<core::Hz>{16000}};

/// Shapes of the bands of every preset (programma-dsp-v6.md, 3.3): a low
/// shelf, eight peaks and a high shelf.
constexpr std::array<CurveBandType, core::kEqStageCount> kFactoryShapes{
    CurveBandType::LowShelf, CurveBandType::Peak, CurveBandType::Peak,
    CurveBandType::Peak,     CurveBandType::Peak, CurveBandType::Peak,
    CurveBandType::Peak,     CurveBandType::Peak, CurveBandType::Peak,
    CurveBandType::HighShelf};

/// Q of every factory band: one octave (programma-dsp-v6.md, 3.3).
constexpr double kFactoryBandQ = 1.41;

/// Gains of one preset, in tenths of a dB, from the lowest band.
using FactoryGains = std::array<std::int8_t, core::kEqStageCount>;

/// Gains, in the order of FactoryPreset.
constexpr std::array<FactoryGains, kFactoryPresetCount> kFactoryGains{{
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {10, 20, 20, 0, 0, 0, 5, 10, 20, 15},
    {30, 50, 40, 10, 5, 0, 0, 0, 0, 0},
    {5, 10, 5, 0, 0, 0, 0, 0, 10, 5},
    {-60, -40, -30, 0, 10, 30, 30, 20, -10, -20},
    {-40, -30, -20, 0, 0, 20, 15, 10, -20, -20},
    {45, 45, 30, -30, -45, -25, 10, 35, 60, 65},
    {-15, -15, 25, 45, 45, 30, 10, -10, -15, -15},
    {55, 55, 45, 10, 0, -5, -30, -40, -40, -5},
    {-35, -35, 0, 25, 30, 35, 35, 30, 20, 10},
    {60, 60, 60, 40, 30, 0, -25, -35, -35, 0},
    {20, 30, 20, 10, -10, -10, 0, 10, 20, 20},
}};

}  // namespace dsp
