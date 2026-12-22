// uses-cert: stamp-file GOLD AA5E-CEA3-DA82-A60A
/// @file
/// Ranges, start values and member names of the DSP features. The ranges are
/// those the legacy firmware clamped to; a value outside them is refused.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace api {

/// Inputs that have a trim: radio, Bluetooth and ESP32.
constexpr std::size_t kTrimInputs = 3;

/// Equalizer stages after the six of the profile: 6 to 9.
constexpr std::size_t kEqTailStages = 4;

/// Stages the adaptive sound moves.
constexpr std::size_t kAdaptiveStages = 4;

/// Balance, from all left to all right.
// uses-cert: stamp GOLD 54B5-A218-FBF3-DCA4
struct BalanceRange {
    /// Smallest value.
    static constexpr double kMin = -1;
    /// Largest value.
    static constexpr double kMax = 1;
    /// Value at the start.
    static constexpr double kStart = 0;
};

/// Stereo width: 0 is mono, 1 as recorded.
// uses-cert: stamp GOLD 4859-51D1-7C10-74BD
struct WidthRange {
    /// Smallest value.
    static constexpr double kMin = 0;
    /// Largest value.
    static constexpr double kMax = 1.5;
    /// Value at the start.
    static constexpr double kStart = 1;
};

/// Strength of the bass enhancer.
// uses-cert: stamp GOLD 4738-EC4B-D51D-B746
struct BassIntensityRange {
    /// Smallest value.
    static constexpr double kMin = 0;
    /// Largest value.
    static constexpr double kMax = 2;
    /// Value at the start.
    static constexpr double kStart = 1;
};

/// Level of the programme under a beep, in dB.
// uses-cert: stamp GOLD 4CCB-B4B9-7D2C-43C5
struct DuckRange {
    /// Smallest value.
    static constexpr double kMin = -40;
    /// Largest value.
    static constexpr double kMax = 0;
    /// Value at the start.
    static constexpr double kStart = -12;
};

/// Delay of the TOSLINK output, in milliseconds.
// uses-cert: stamp GOLD 2097-22DF-7FD0-7A4C
struct ToslinkDelayRange {
    /// Smallest value.
    static constexpr double kMin = 0;
    /// Largest value.
    static constexpr double kMax = 150;
    /// Value at the start.
    static constexpr double kStart = 0;
};

/// Strength of the adaptive sound.
// uses-cert: stamp GOLD CEFA-104B-E108-52E4
struct StrengthRange {
    /// Smallest value.
    static constexpr double kMin = 0;
    /// Largest value.
    static constexpr double kMax = 1;
    /// Value at the start.
    static constexpr double kStart = 0.5;
};

/// Largest gain of the automatic level, in dB.
// uses-cert: stamp GOLD E65F-0C3B-DA00-7BC1
struct AutoLevelRange {
    /// Smallest value.
    static constexpr double kMin = 0;
    /// Largest value.
    static constexpr double kMax = 18;
    /// Value at the start.
    static constexpr double kStart = 6;
};

/// Trim of one input, in dB.
// uses-cert: stamp GOLD 7DB4-3432-9127-4A54
struct TrimRange {
    /// Smallest value.
    static constexpr double kMin = -24;
    /// Largest value.
    static constexpr double kMax = 12;
    /// Value at the start.
    static constexpr double kStart = 0;
};

/// Gain of one equalizer stage, in dB.
// uses-cert: stamp GOLD 28FA-6DB7-5519-5449
struct TailGainRange {
    /// Smallest value.
    static constexpr double kMin = -12;
    /// Largest value.
    static constexpr double kMax = 12;
    /// Value at the start.
    static constexpr double kStart = 0;
};

/// Centre of one equalizer stage, in Hz.
// uses-cert: stamp GOLD D9B2-E1C7-6274-495E
struct TailFrequencyRange {
    /// Smallest value.
    static constexpr double kMin = 20;
    /// Largest value.
    static constexpr double kMax = 20000;
    /// Value at the start.
    static constexpr double kStart = 1000;
};

/// Quality factor of one equalizer stage.
// uses-cert: stamp GOLD 2695-A4FF-4BFB-08FF
struct TailQRange {
    /// Smallest value.
    static constexpr double kMin = 0.1;
    /// Largest value.
    static constexpr double kMax = 10;
    /// Value at the start.
    static constexpr double kStart = 1;
};

}  // namespace api

namespace api::feature_keys {

constexpr std::string_view kBalance = "balance";
constexpr std::string_view kWidth = "width";
constexpr std::string_view kMono = "mono";
constexpr std::string_view kLoudness = "loudness";
constexpr std::string_view kNightMode = "night_mode";
constexpr std::string_view kBassEnhancer = "bass_enhancer";
constexpr std::string_view kBassIntensity = "bass_intensity";
constexpr std::string_view kDuckDb = "duck_db";
constexpr std::string_view kToslinkDelayMs = "toslink_delay_ms";
constexpr std::string_view kAdaptive = "adaptive";
constexpr std::string_view kAdaptiveStrength = "adaptive_strength";
constexpr std::string_view kAutoLevelMaxGainDb = "autolevel_max_gain_db";
constexpr std::string_view kAdaptiveContent = "adaptive_content";
constexpr std::string_view kAdaptiveGainsDb = "adaptive_gains_db";
constexpr std::string_view kForeignProgram = "foreign_program";
constexpr std::string_view kTest = "test";

/// The trims, in the order radio, Bluetooth, ESP32.
constexpr std::array<std::string_view, kTrimInputs> kTrims{
    "trim_radio_db", "trim_bt_db", "trim_esp32_db"};

/// The three names of one equalizer stage.
// uses-cert: stamp GOLD DA71-C338-A959-813A
struct StageKeys {
    /// Name of its gain.
    std::string_view gain;
    /// Name of its centre.
    std::string_view frequency;
    /// Name of its quality factor.
    std::string_view q;
};

/// The equalizer stages 6 to 9.
constexpr std::array<StageKeys, kEqTailStages> kEqTail{{
    {"eq6_gain_db", "eq6_hz", "eq6_q"},
    {"eq7_gain_db", "eq7_hz", "eq7_q"},
    {"eq8_gain_db", "eq8_hz", "eq8_q"},
    {"eq9_gain_db", "eq9_hz", "eq9_q"},
}};

/// Names of the test signals, in the order of TestSignal.
constexpr std::array<std::string_view, 3> kSignalNames{"off", "tone",
                                                       "pink"};

/// Names of the heard content, in the order of HeardContent.
constexpr std::array<std::string_view, 3> kContentNames{"unknown", "speech",
                                                        "music"};

}  // namespace api::feature_keys
