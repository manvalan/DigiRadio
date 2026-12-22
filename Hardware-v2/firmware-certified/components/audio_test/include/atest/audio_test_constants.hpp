// uses-cert: stamp-file GOLD D4BB-1EE8-0D22-A00F
/// @file
/// Times, levels and tones of the audio test. Values only.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"
#include "dsp/meter_types.hpp"
#include "radio_api/radio_test_source.hpp"

namespace atest {

/// Lines the test tries.
constexpr std::size_t kAudioLineCount = 5;

/// Wait after the source or its tone changes.
constexpr core::Delay<core::ms> kSettleAfterSource{1000};
/// Wait after a change in the DSP.
constexpr core::Delay<core::ms> kSettleAfterDsp{300};
/// Longest wait for one measure of the DSP task.
constexpr core::Delay<core::ms> kProbeTimeout{2500};
/// Ten reads a tenth of a period apart, for a 1 kHz tone.
constexpr dsp::PhaseSpread kOneKilohertzSpread{
    core::Delay<core::us>{100}, dsp::MeterReads::fixed(10)};

/// The meters of each line.
constexpr dsp::StereoMeter kRadioMeter{
    dsp::MeterId::RadioLeft, dsp::MeterId::RadioRight};

/// Least level of the radio tone at the DSP input.
constexpr core::Level<core::ddBFS> kOnRadio{-200};
/// A source silenced is at least this far down.
constexpr core::Level<core::ddB> kContrast{300};

/// Test tone of the tuner.
constexpr radio_api::ToneFrequency kRadioToneHz =
    radio_api::ToneFrequency::fixed(core::Frequency<core::Hz>{1000});
constexpr radio_api::ToneAmplitude kRadioToneAmplitude =
    radio_api::ToneAmplitude::fixed(31);

}  // namespace atest
