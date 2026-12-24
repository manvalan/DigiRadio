// uses-cert: stamp-file GOLD D3F9-0C12-80F9-BB3C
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
// uses-cert: stamp GOLD 863D-43DA-199D-F7A8
struct BalanceRange {
    /// Smallest value.
    static constexpr double kMin = -1;
    /// Largest value.
    static constexpr double kMax = 1;
    /// Value at the start.
    static constexpr double kStart = 0;
};

/// Stereo width: 0 is mono, 1 as recorded.
// uses-cert: stamp GOLD B7D7-6054-4874-5AE6
struct WidthRange {
    /// Smallest value.
    static constexpr double kMin = 0;
    /// Largest value.
    static constexpr double kMax = 1.5;
    /// Value at the start.
    static constexpr double kStart = 1;
};

/// Strength of the bass enhancer.
// uses-cert: stamp GOLD 19A5-D37C-1564-4E8F
struct BassIntensityRange {
    /// Smallest value.
    static constexpr double kMin = 0;
    /// Largest value.
    static constexpr double kMax = 2;
    /// Value at the start.
    static constexpr double kStart = 1;
};

/// Level of the programme under a beep, in dB.
// uses-cert: stamp GOLD CF00-8B9B-6DAF-5C86
struct DuckRange {
    /// Smallest value.
    static constexpr double kMin = -40;
    /// Largest value.
    static constexpr double kMax = 0;
    /// Value at the start.
    static constexpr double kStart = -12;
};

/// Delay of the TOSLINK output, in milliseconds.
// uses-cert: stamp GOLD E11F-3DC0-B82E-DE88
struct ToslinkDelayRange {
    /// Smallest value.
    static constexpr double kMin = 0;
    /// Largest value.
    static constexpr double kMax = 150;
    /// Value at the start.
    static constexpr double kStart = 0;
};

/// Strength of the adaptive sound.
// uses-cert: stamp GOLD A812-AC71-4056-BE27
struct StrengthRange {
    /// Smallest value.
    static constexpr double kMin = 0;
    /// Largest value.
    static constexpr double kMax = 1;
    /// Value at the start.
    static constexpr double kStart = 0.5;
};

/// Largest gain of the automatic level, in dB.
// uses-cert: stamp GOLD 2A4F-3E5E-8BBB-61B0
struct AutoLevelRange {
    /// Smallest value.
    static constexpr double kMin = 0;
    /// Largest value.
    static constexpr double kMax = 18;
    /// Value at the start.
    static constexpr double kStart = 6;
};

/// Trim of one input, in dB.
// uses-cert: stamp GOLD FC4F-E277-248C-1F94
struct TrimRange {
    /// Smallest value.
    static constexpr double kMin = -24;
    /// Largest value.
    static constexpr double kMax = 12;
    /// Value at the start.
    static constexpr double kStart = 0;
};

/// Gain of one equalizer stage, in dB.
// uses-cert: stamp GOLD E0D2-86C8-6CE8-C377
struct TailGainRange {
    /// Smallest value.
    static constexpr double kMin = -12;
    /// Largest value.
    static constexpr double kMax = 12;
    /// Value at the start.
    static constexpr double kStart = 0;
};

/// Centre of one equalizer stage, in Hz.
// uses-cert: stamp GOLD B9C9-766F-F69B-5FA1
struct TailFrequencyRange {
    /// Smallest value.
    static constexpr double kMin = 20;
    /// Largest value.
    static constexpr double kMax = 20000;
    /// Value at the start.
    static constexpr double kStart = 1000;
};

/// Quality factor of one equalizer stage.
// uses-cert: stamp GOLD 467E-4A9B-DD71-76BF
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
// uses-cert: stamp GOLD 1D5C-E1D1-EC61-F029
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
