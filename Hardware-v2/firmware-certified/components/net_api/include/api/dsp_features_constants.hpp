// uses-cert: stamp-file GOLD 7762-B626-F345-5368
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
// uses-cert: stamp GOLD FC56-A368-318D-21A5
struct BalanceRange {
    static constexpr double kMin = -1;
    static constexpr double kMax = 1;
    static constexpr double kStart = 0;
};

/// Stereo width: 0 is mono, 1 as recorded.
// uses-cert: stamp GOLD B386-AB61-7E91-6929
struct WidthRange {
    static constexpr double kMin = 0;
    static constexpr double kMax = 1.5;
    static constexpr double kStart = 1;
};

/// Strength of the bass enhancer.
// uses-cert: stamp GOLD FDCE-8062-C241-F2CF
struct BassIntensityRange {
    static constexpr double kMin = 0;
    static constexpr double kMax = 2;
    static constexpr double kStart = 1;
};

/// Level of the programme under a beep, in dB.
// uses-cert: stamp GOLD B08E-E4D7-251B-4F50
struct DuckRange {
    static constexpr double kMin = -40;
    static constexpr double kMax = 0;
    static constexpr double kStart = -12;
};

/// Delay of the TOSLINK output, in milliseconds.
// uses-cert: stamp GOLD 3068-D4D7-61CA-85ED
struct ToslinkDelayRange {
    static constexpr double kMin = 0;
    static constexpr double kMax = 150;
    static constexpr double kStart = 0;
};

/// Strength of the adaptive sound.
// uses-cert: stamp GOLD 7C29-7296-007E-98E9
struct StrengthRange {
    static constexpr double kMin = 0;
    static constexpr double kMax = 1;
    static constexpr double kStart = 0.5;
};

/// Largest gain of the automatic level, in dB.
// uses-cert: stamp GOLD 3105-8F3F-BC57-6063
struct AutoLevelRange {
    static constexpr double kMin = 0;
    static constexpr double kMax = 18;
    static constexpr double kStart = 6;
};

/// Trim of one input, in dB.
// uses-cert: stamp GOLD F881-1E0C-0EF8-441A
struct TrimRange {
    static constexpr double kMin = -24;
    static constexpr double kMax = 12;
    static constexpr double kStart = 0;
};

/// Gain of one equalizer stage, in dB.
// uses-cert: stamp GOLD CD9A-E508-01EE-4499
struct TailGainRange {
    static constexpr double kMin = -12;
    static constexpr double kMax = 12;
    static constexpr double kStart = 0;
};

/// Centre of one equalizer stage, in Hz.
// uses-cert: stamp GOLD 877B-5925-EAAC-1B12
struct TailFrequencyRange {
    static constexpr double kMin = 20;
    static constexpr double kMax = 20000;
    static constexpr double kStart = 1000;
};

/// Quality factor of one equalizer stage.
// uses-cert: stamp GOLD 08DE-5686-0322-E7C0
struct TailQRange {
    static constexpr double kMin = 0.1;
    static constexpr double kMax = 10;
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
// uses-cert: stamp GOLD 001B-A534-8790-C138
struct StageKeys {
    std::string_view gain;
    std::string_view frequency;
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
