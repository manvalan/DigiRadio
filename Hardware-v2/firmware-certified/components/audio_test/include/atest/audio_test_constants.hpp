// uses-cert: stamp-file GOLD BE5A-A556-B078-0C9C
/// @file
/// Times, levels and tones of the audio test. Values only.
#pragma once

#include <cstddef>

#include "aio/i2s_probe.hpp"
#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"
#include "dsp/meter_types.hpp"
#include "radio_api/radio_test_source.hpp"

namespace atest {

/// Lines the test tries.
constexpr std::size_t kAudioLineCount = 5;

/// Time after which the test gives up the lines not yet tried.
constexpr core::Delay<core::ms> kWholeTestTimeout{30000};

/// Times the restore of the test signal is tried again.
constexpr std::size_t kRestoreRetries = 2;
/// Longest wait for a program downloaded again, and the time between two
/// looks.
constexpr core::Delay<core::ms> kReloadBudget{5000};
constexpr core::Delay<core::ms> kReloadPoll{100};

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

constexpr dsp::StereoMeter kEsp32Meter{
    dsp::MeterId::Esp32Left, dsp::MeterId::Esp32Right};

/// What the ESP32 must hear of the DSP tone.
constexpr aio::ToneExpectation kDspToneAtEsp32{
    aio::ProbeFrequency::fixed(core::Frequency<core::Hz>{1000}),
    aio::ProbeLevel::fixed(core::Level<core::ddBFS>{-400})};
/// What the ESP32 sends to the DSP, and for how long.
constexpr aio::ProbeTone kEsp32Tone{
    aio::ProbeFrequency::fixed(core::Frequency<core::Hz>{1000}),
    aio::ProbeLevel::fixed(core::Level<core::ddBFS>{-120}),
    aio::ProbeChannels::Both};
constexpr aio::ProbeDuration kEsp32ToneTime =
    aio::ProbeDuration::fixed(core::Delay<core::ms>{700});
/// How long after the send begins the DSP reads its input: inside the tone
/// with a tick of the DSP task to spare on either side.
constexpr core::Delay<core::ms> kEsp32ProbeDelay{400};
/// Least level of the ESP32 tone at the DSP input.
constexpr core::Level<core::ddBFS> kOnEsp32Input{-200};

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
