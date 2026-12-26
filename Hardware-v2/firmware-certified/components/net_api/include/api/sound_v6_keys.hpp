// uses-cert: stamp-file GOLD BB18-E088-7293-5152
/// @file
/// Member names and words of the bodies of the v6 sound routes. Those the
/// app already knows are in api/json_keys.hpp and api/mixer_keys.hpp.
/// Values only: no function lives here.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace api::keys {

constexpr std::string_view kRouting = "routing";
constexpr std::string_view kAvailable = "available";
constexpr std::string_view kInput = "input";
constexpr std::string_view kHeadroomDb = "headroom_db";
constexpr std::string_view kScene = "scene";
constexpr std::string_view kKind = "kind";
constexpr std::string_view kLevelLeftDb = "level_l_db";
constexpr std::string_view kLevelRightDb = "level_r_db";
constexpr std::string_view kUsed = "used";
constexpr std::string_view kType = "type";
constexpr std::string_view kBandHz = "freq_hz";
constexpr std::string_view kBoostDb = "boost_db";
constexpr std::string_view kPreset = "preset";
constexpr std::string_view kStages = "stages";
constexpr std::string_view kCorrection = "correction";
constexpr std::string_view kDelayMs = "delay_ms";
constexpr std::string_view kFeedforward0 = "b0";
constexpr std::string_view kFeedforward1 = "b1";
constexpr std::string_view kFeedforward2 = "b2";
constexpr std::string_view kFeedback1 = "a1";
constexpr std::string_view kFeedback2 = "a2";

}  // namespace api::keys

namespace api::words {

/// Values of "kind" of a scene or preset; "factory" and "user" are also
/// the members of the two lists.
constexpr std::string_view kFactoryKind = "factory";
constexpr std::string_view kUserKind = "user";
constexpr std::string_view kCustomKind = "custom";

/// Names of the refusals, in the order of SoundRefusal.
constexpr std::array<std::string_view, 24> kRefusals{
    "fixed_level",     "no_mute",       "out_of_range",
    "analog_off",      "busy",          "always_on",
    "unpaired_levels", "unknown_scene",   "unknown_preset",
    "read_only",       "bad_name",        "unstable_filter",
    "too_many_stages", "dsp_failed",      "store_failed",
    "input_unavailable", "input_unavailable", "input_unavailable",
    "sound_held",     "sound_held",      "sound_held",
    "sound_held",     "sound_held",    "sound_held"};

/// In the order of dsp::mixer::FactoryScene.
constexpr std::array<std::string_view, 4> kFactoryScenes{
    "radio", "bluetooth", "web_radio", "radio_phone"};

/// In the order of dsp::mixer::StereoRouting.
constexpr std::array<std::string_view, 5> kRoutings{
    "stereo", "mono", "swapped", "left", "right"};

/// In the order of dsp::mixer::OutputPower.
constexpr std::array<std::string_view, 2> kPowers{"off", "on"};

/// In the order of dsp::CurveBandType.
constexpr std::array<std::string_view, 6> kBandTypes{
    "low_shelf", "peak", "high_shelf", "high_pass", "low_pass", "notch"};

/// Ids of the factory presets, in the order of dsp::FactoryPreset.
constexpr std::array<std::string_view, 12> kPresetIds{
    "neutral", "music", "bass",  "classical", "voice", "night",
    "rock",    "pop",   "dance", "live",      "large_hall", "jazz"};

/// Names the app shows for them, in the same order.
constexpr std::array<std::string_view, 12> kPresetNames{
    "Neutro", "Musica", "Bassi", "Classica", "Voce", "Notte",
    "Rock",   "Pop",    "Dance", "Live",     "Sala grande", "Jazz"};

}  // namespace api::words
