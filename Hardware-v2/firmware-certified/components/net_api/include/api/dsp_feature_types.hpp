// uses-cert: stamp-file GOLD 5A06-8132-E5E8-FB96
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
// uses-cert: stamp GOLD B2CA-0DA3-7D19-5332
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
// uses-cert: stamp GOLD CB5B-7555-37D1-87A5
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
// uses-cert: stamp GOLD AECD-E0BF-9764-C7BA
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
// uses-cert: stamp GOLD FAAA-36D4-72C3-61D5
struct InputTrim {
    /// The trim.
    TrimLevel level = TrimLevel::fixed(TrimRange::kStart);
};

/// One equalizer stage after those of the profile.
// uses-cert: stamp GOLD D8F8-993E-7A6E-085A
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
// uses-cert: stamp GOLD 1988-39D7-AE96-FF6D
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
// uses-cert: stamp GOLD 37DA-1556-B6B1-56F6
struct AdaptiveStage {
    /// The gain.
    TailGain gain = TailGain::fixed(TailGainRange::kStart);
};

/// What the adaptive sound is doing.
// uses-cert: stamp GOLD 7D8D-AD03-F69E-BE72
struct AdaptiveReport {
    /// Heard content.
    HeardContent content = HeardContent::Unknown;
    /// Its gains.
    std::array<AdaptiveStage, kAdaptiveStages> stages{};
};

/// Settings and state, as GET shows them.
// uses-cert: stamp GOLD 4267-63A5-A67F-E23E
struct DspFeaturesView {
    /// Settings.
    DspFeatureSettings settings;
    /// Adaptive sound.
    AdaptiveReport adaptive;
    /// Whose program runs.
    ProgramOrigin foreign = ProgramOrigin::Own;
};

/// Changes of the image; what is absent stays.
// uses-cert: stamp GOLD B492-7CB4-00CD-0EDE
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
// uses-cert: stamp GOLD 494B-098E-2406-3B27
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
// uses-cert: stamp GOLD 9970-9716-38A7-42F2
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
// uses-cert: stamp GOLD 524C-14BB-00D9-DDC0
struct EqTailChange {
    /// Gain.
    std::optional<TailGain> gain;
    /// Centre.
    std::optional<TailFrequency> frequency;
    /// Quality factor.
    std::optional<TailQ> q;
};

/// A partial change, already checked as a whole.
// uses-cert: stamp GOLD EA72-3EE7-BDAD-07EB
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
