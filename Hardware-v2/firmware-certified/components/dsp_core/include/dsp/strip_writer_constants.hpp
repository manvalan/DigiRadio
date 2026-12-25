// uses-cert: stamp-file GOLD 89CD-18FE-72C4-5A20
/// @file
/// Cells, words and steps of the writers of the v6 strips. Values only: no
/// function lives here.
#pragma once

#include <array>
#include <cstdint>

#include "core/quantity.hpp"
#include "dsp/audio_constants.hpp"
#include "dsp/cell_map_v6_constants.hpp"
#include "dsp/cell_map_v6_inputs_constants.hpp"
#include "dsp/cell_map_v6_strips_constants.hpp"
#include "dsp/mixer_constants.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp::mixer {

/// Tenths of a dB in one dB.
constexpr double kTenthsPerDecibel = 10.0;

/// Largest change of one step of the gain of a strip: the step of the
/// speaker volume, kVolumeStepDb, in tenths of a dB.
constexpr core::Level<core::ddB> kStripGainStep{
    static_cast<std::int32_t>(kVolumeStepDb * kTenthsPerDecibel)};

/// Largest change of one step while a failed cross is brought back: three
/// steps in one, so that the failed command and its repair together still end
/// within the time of one command of the bus.
constexpr core::Level<core::ddB> kStripRecoveryStep{
    kStripGainStep.value() + kStripGainStep.value() + kStripGainStep.value()};

/// Wait between two steps of a strip: one audio frame, as after a safeload.
constexpr std::uint32_t kStripStepWaitMs = kSafeloadSettleMs;

/// Wait for the hardware slew of a strip mute before what it hides changes.
constexpr std::uint32_t kStripMuteSlewMs = kSourceMuteSlewMs;

/// Volume cells of the inputs, in the order of MixerInput.
constexpr std::array<StereoCells, kMixerStripCount> kInputVolumeCells{{
    {addressOf(v6::kCellInVolRadioLeft),
     addressOf(v6::kCellInVolRadioRight)},
    {addressOf(v6::kCellInVolBluetoothLeft),
     addressOf(v6::kCellInVolBluetoothRight)},
    {addressOf(v6::kCellInVolEsp32Left),
     addressOf(v6::kCellInVolEsp32Right)},
}};

/// Mute cells of the inputs, in the order of MixerInput.
constexpr std::array<StereoCells, kMixerStripCount> kInputMuteCells{{
    {addressOf(v6::kCellInMuteRadioLeft),
     addressOf(v6::kCellInMuteRadioRight)},
    {addressOf(v6::kCellInMuteBluetoothLeft),
     addressOf(v6::kCellInMuteBluetoothRight)},
    {addressOf(v6::kCellInMuteEsp32Left),
     addressOf(v6::kCellInMuteEsp32Right)},
}};

/// Headroom cells of the mixed bus.
constexpr StereoCells kHeadroomCells{
    addressOf(v6::kCellMixHeadroomLeft),
    addressOf(v6::kCellMixHeadroomRight)};

/// Volume cells of the outputs, in the order of MixerOutput. Those of the
/// Bluetooth speaker are the master volume, written by its own owner.
constexpr std::array<StereoCells, kMixerStripCount> kOutputVolumeCells{{
    {v6::kCellMasterVolLeft, v6::kCellMasterVolRight},
    {addressOf(v6::kCellOutVolToslinkLeft),
     addressOf(v6::kCellOutVolToslinkRight)},
    {addressOf(v6::kCellOutVolEsp32Left),
     addressOf(v6::kCellOutVolEsp32Right)},
}};

/// Mute cells of the outputs, in the order of MixerOutput.
constexpr std::array<StereoCells, kMixerStripCount> kOutputMuteCellsV6{{
    {v6::kCellOutputMuteLeft, v6::kCellOutputMuteRight},
    {addressOf(v6::kCellOutMuteToslinkLeft),
     addressOf(v6::kCellOutMuteToslinkRight)},
    {addressOf(v6::kCellOutMuteEsp32Left),
     addressOf(v6::kCellOutMuteEsp32Right)},
}};

/// First cell of the four of each output matrix, in the order of
/// MixerOutput: left to left, right to left, left to right, right to right.
constexpr std::array<CellAddress, kMixerStripCount> kOutputMatrixCells{
    v6::kCellOutMatrixBluetooth, v6::kCellOutMatrixToslink,
    v6::kCellOutMatrixEsp32};

}  // namespace dsp::mixer
