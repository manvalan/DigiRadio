// uses-cert: stamp-file GOLD 1418-8BA0-54D6-6E38
/// @file
/// Counts and transfers of the tests of the equalizer bank switch. Values
/// only: no function lives here.
#pragma once

#include <cstddef>
#include <cstdint>

namespace dsp::test {

/// Stages of one bank and cells of one stage.
constexpr std::size_t kBankStages = 10;
constexpr std::size_t kStageCells = 5;

/// Cells of the coefficients of one bank.
constexpr std::size_t kBankCells = 50;

/// Steps of the fade between the banks and cells written at each.
constexpr std::size_t kFadeSteps = 10;
constexpr std::size_t kFadeStepCells = 4;

/// Cells of the whole fade.
constexpr std::size_t kFadeCells = 40;

/// One-millisecond waits of a change that leaves the headroom alone: one
/// per stage, one per fade cell, one between two steps.
constexpr std::size_t kWaitsOfOneChange = 59;

/// Transfers of the coefficient phase: seven writes and five reads a stage.
constexpr std::size_t kCoefficientTransfers = 120;

/// A transfer inside the coefficient phase and one inside the fade, and one
/// inside the settle that follows.
constexpr std::size_t kTransferMidCoefficients = 50;
constexpr std::size_t kTransferMidBankFade = 160;
constexpr std::size_t kTransferInBankSettle = 10;

/// The last transfer of a fade that keeps the headroom: the trigger of the
/// last cell.
constexpr std::size_t kTransferLastOfFade = 240;

}  // namespace dsp::test
