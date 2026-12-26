// uses-cert: stamp-file GOLD F08D-15AF-E922-60DD
/// @file
/// Cells and timing of the two banks of the v6 equalizer. Values only: no
/// function lives here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "dsp/audio_constants.hpp"
#include "dsp/cell_map_v6_constants.hpp"
#include "dsp/cell_map_v6_program_bus_constants.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/strip_writer_constants.hpp"

namespace dsp::mixer {

/// Length of the cross between the banks (plan 4.k: about 50 ms).
constexpr std::uint32_t kEqFadeTimeMs = 50;

/// Cells written at each step, none next to another: one safeload each.
constexpr std::uint32_t kEqFadeCellsPerStep = 4;

/// Wait between two steps of the cross.
constexpr std::uint32_t kEqFadeStepWaitMs = kStripStepWaitMs;

/// How long a step takes: its safeloads and the wait.
constexpr std::uint32_t kEqFadeStepMs =
    kEqFadeCellsPerStep * kSafeloadSettleMs + kEqFadeStepWaitMs;

/// Equal steps of the cross.
constexpr std::int32_t kEqFadeSteps = kEqFadeTimeMs / kEqFadeStepMs;

/// First cell of each stage of the two banks, A then B.
constexpr std::array<std::array<std::uint16_t, v6::kEqAStageCount>, 2>
    kEqBankStages{v6::kEqABase, v6::kEqBBase};

/// Fade cells of the two banks, A then B.
constexpr std::array<StereoCells, 2> kEqBankFadeCells{{
    {addressOf(v6::kCellEqFadeALeft), addressOf(v6::kCellEqFadeARight)},
    {addressOf(v6::kCellEqFadeBLeft), addressOf(v6::kCellEqFadeBRight)},
}};

}  // namespace dsp::mixer
