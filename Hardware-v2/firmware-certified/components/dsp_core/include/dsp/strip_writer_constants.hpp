// uses-cert: stamp-file GOLD A171-758D-A4EE-D5FA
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

/// Largest change of one step of the gain of a strip: half the step of the
/// speaker volume, as the plan asks no more than this.
constexpr core::Level<core::ddB> kStripGainStep{15};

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

}  // namespace dsp::mixer
