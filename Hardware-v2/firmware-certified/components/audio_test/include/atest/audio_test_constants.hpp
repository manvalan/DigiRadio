// uses-cert: stamp-file GOLD 1F92-4679-80B0-6D7B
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

constexpr dsp::StereoMeter kSpeakerMeter{
    dsp::MeterId::OutBluetoothLeft, dsp::MeterId::OutBluetoothRight};

/// Master volume while the tone may reach a speaker: quiet but audible.
constexpr core::VolumeLevel kTestVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-400});
/// Least level of the DSP tone on the speaker output: -40 dBFS at 0 dB of
/// volume, lowered by kTestVolume.
constexpr core::Level<core::ddBFS> kOnSpeaker{-800};
/// Longest wait for a fresh A2DP reading, and the time between two looks.
constexpr core::Delay<core::ms> kA2dpProbeBudget{500};
constexpr core::Delay<core::ms> kA2dpPoll{50};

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
