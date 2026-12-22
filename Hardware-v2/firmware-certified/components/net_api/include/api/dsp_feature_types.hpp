// uses-cert: stamp-file GOLD 8D44-F91D-35B9-9091
/// @file
/// The values of the DSP features, their state and a change of them.
#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "api/dsp_features_constants.hpp"
#include "core/bounded.hpp"

namespace api {

/// A function that is off or on.
enum class SwitchState : std::uint8_t { Off, On };

/// What the outputs play: the programme or a test signal.
enum class TestSignal : std::uint8_t { Off, Tone, Pink };

/// What the adaptive sound hears.
enum class HeardContent : std::uint8_t { Unknown, Speech, Music };

/// Foreign once SigmaStudio+ wrote another program over the one of the app.
enum class ProgramOrigin : std::uint8_t { Own, Foreign };

/// Balance of the outputs.
using Balance = core::Bounded<double, BalanceRange>;
/// Stereo width.
using StereoWidth = core::Bounded<double, WidthRange>;
/// Strength of the bass enhancer.
using BassIntensity = core::Bounded<double, BassIntensityRange>;
/// Level under a beep.
using DuckLevel = core::Bounded<double, DuckRange>;
/// Delay of the TOSLINK output.
using ToslinkDelay = core::Bounded<double, ToslinkDelayRange>;
/// Strength of the adaptive sound.
using AdaptiveStrength = core::Bounded<double, StrengthRange>;
/// Largest gain of the automatic level.
using AutoLevelGain = core::Bounded<double, AutoLevelRange>;
/// Trim of an input.
using TrimLevel = core::Bounded<double, TrimRange>;
/// Gain of an equalizer stage.
using TailGain = core::Bounded<double, TailGainRange>;
/// Centre of an equalizer stage.
using TailFrequency = core::Bounded<double, TailFrequencyRange>;
/// Quality factor of an equalizer stage.
using TailQ = core::Bounded<double, TailQRange>;

/// Image of the outputs.
// uses-cert: stamp GOLD 7E3E-75D2-D1A5-4AE2
struct StageSettings {
    /// Balance.
    Balance balance = Balance::fixed(BalanceRange::kStart);
    /// Width.
    StereoWidth width = StereoWidth::fixed(WidthRange::kStart);
    /// Mono sum.
    SwitchState mono = SwitchState::Off;
    /// TOSLINK delay.
    ToslinkDelay toslinkDelay =
        ToslinkDelay::fixed(ToslinkDelayRange::kStart);
};

/// Colour of the sound.
// uses-cert: stamp GOLD CE98-B6ED-3EE5-1A4B
struct ToneSettings {
    /// Loudness.
    SwitchState loudness = SwitchState::Off;
    /// Night mode.
    SwitchState nightMode = SwitchState::Off;
    /// Bass enhancer.
    SwitchState bassEnhancer = SwitchState::Off;
    /// Its strength.
    BassIntensity bassIntensity =
        BassIntensity::fixed(BassIntensityRange::kStart);
};

/// What moves with the signal.
// uses-cert: stamp GOLD 0CC7-BC96-540B-2FC4
struct DynamicsSettings {
    /// Ducking under a beep.
    DuckLevel duck = DuckLevel::fixed(DuckRange::kStart);
    /// Automatic level.
    AutoLevelGain autoLevel = AutoLevelGain::fixed(AutoLevelRange::kStart);
    /// Adaptive sound.
    SwitchState adaptive = SwitchState::Off;
    /// Its strength.
    AdaptiveStrength strength =
        AdaptiveStrength::fixed(StrengthRange::kStart);
};

/// Trim of one input.
// uses-cert: stamp GOLD 94D5-4DD3-E89B-7E1D
struct InputTrim {
    /// The trim.
    TrimLevel level = TrimLevel::fixed(TrimRange::kStart);
};

/// One equalizer stage after those of the profile.
// uses-cert: stamp GOLD A817-AE80-5B6D-380A
struct EqTailBand {
    /// Gain.
    TailGain gain = TailGain::fixed(TailGainRange::kStart);
    /// Centre.
    TailFrequency frequency =
        TailFrequency::fixed(TailFrequencyRange::kStart);
    /// Quality factor.
    TailQ q = TailQ::fixed(TailQRange::kStart);
};

/// Every setting.
// uses-cert: stamp GOLD 9942-3264-BEAB-32E8
struct DspFeatureSettings {
    /// Image.
    StageSettings stage;
    /// Colour.
    ToneSettings tone;
    /// Dynamics.
    DynamicsSettings dynamics;
    /// Trims: radio, Bluetooth, ESP32.
    std::array<InputTrim, kTrimInputs> trims{};
    /// Stages 6 to 9.
    std::array<EqTailBand, kEqTailStages> eq{};
    /// Test signal.
    TestSignal test = TestSignal::Off;
};

/// Gain the adaptive sound has on one stage now.
// uses-cert: stamp GOLD 6CF2-FD1A-283E-4593
struct AdaptiveStage {
    /// The gain.
    TailGain gain = TailGain::fixed(TailGainRange::kStart);
};

/// What the adaptive sound is doing.
// uses-cert: stamp GOLD 8ED1-B7B8-1373-C696
struct AdaptiveReport {
    /// Heard content.
    HeardContent content = HeardContent::Unknown;
    /// Its gains.
    std::array<AdaptiveStage, kAdaptiveStages> stages{};
};

/// Settings and state, as GET shows them.
// uses-cert: stamp GOLD CA72-5A94-24F0-5838
struct DspFeaturesView {
    /// Settings.
    DspFeatureSettings settings;
    /// Adaptive sound.
    AdaptiveReport adaptive;
    /// Whose program runs.
    ProgramOrigin foreign = ProgramOrigin::Own;
};

/// Changes of the image; what is absent stays.
// uses-cert: stamp GOLD 08F8-C008-9C93-9F67
struct StageChange {
    /// Balance.
    std::optional<Balance> balance;
    /// Width.
    std::optional<StereoWidth> width;
    /// Mono sum.
    std::optional<SwitchState> mono;
    /// TOSLINK delay.
    std::optional<ToslinkDelay> toslinkDelay;
};

/// Changes of the colour.
// uses-cert: stamp GOLD B724-75ED-129D-B9AB
struct ToneChange {
    /// Loudness.
    std::optional<SwitchState> loudness;
    /// Night mode.
    std::optional<SwitchState> nightMode;
    /// Bass enhancer.
    std::optional<SwitchState> bassEnhancer;
    /// Its strength.
    std::optional<BassIntensity> bassIntensity;
};

/// Changes of the dynamics.
// uses-cert: stamp GOLD DF64-4015-F38B-A84A
struct DynamicsChange {
    /// Ducking.
    std::optional<DuckLevel> duck;
    /// Automatic level.
    std::optional<AutoLevelGain> autoLevel;
    /// Adaptive sound.
    std::optional<SwitchState> adaptive;
    /// Its strength.
    std::optional<AdaptiveStrength> strength;
};

/// Changes of one equalizer stage.
// uses-cert: stamp GOLD F33F-964E-6121-9524
struct EqTailChange {
    /// Gain.
    std::optional<TailGain> gain;
    /// Centre.
    std::optional<TailFrequency> frequency;
    /// Quality factor.
    std::optional<TailQ> q;
};

/// A partial change, already checked as a whole.
// uses-cert: stamp GOLD 233A-B58D-75C3-3D89
struct DspFeatureChange {
    /// Image.
    StageChange stage;
    /// Colour.
    ToneChange tone;
    /// Dynamics.
    DynamicsChange dynamics;
    /// Trims.
    std::array<std::optional<TrimLevel>, kTrimInputs> trims{};
    /// Stages 6 to 9.
    std::array<EqTailChange, kEqTailStages> eq{};
    /// Test signal.
    std::optional<TestSignal> test{};
};

}  // namespace api
