// uses-cert: stamp-file GOLD 7059-051B-FA55-7238
/// @file
/// JSON of /api/audio/eq.
#pragma once

#include <string>
#include <string_view>
#include <variant>

#include "api/equalizer.hpp"
#include "api/sound_refusals.hpp"

namespace api {

/// What a PUT plays: a preset, or a curve of its own.
using EqualizerChoice = std::variant<dsp::PresetId, dsp::EqCurve>;

/// Where a POST saves the curve that plays, and under what name.
// uses-cert: stamp GOLD FA06-B615-71EE-7A29
struct EqualizerSave {
    /// The slot of the user.
    dsp::UserPresetSlot slot;
    /// The name given.
    dsp::PresetName name;
};

/// Body of GET: the preset that plays, the ten bands, their largest boost,
/// the factory presets with the names the app shows and the slots.
[[nodiscard]] std::string serializeEqualizer(const EqualizerView& view);

/// {"preset":{"kind":..}} or {"bands":[ten bands]}, not both. UnknownPreset
/// for a preset that is not there, OutOfRange (the refusal) for a value no
/// band takes: then no band is taken.
[[nodiscard]] Parsed<EqualizerChoice> parseEqualizerChoice(
    std::string_view body);

/// {"slot":n,"name":".."}. ReadOnly for a body of kind "factory",
/// UnknownPreset for a slot that is not there, BadName for a name that is
/// empty or too long.
[[nodiscard]] Parsed<EqualizerSave> parseEqualizerSave(std::string_view body);

/// The slot of a DELETE: {"slot":n}, with the refusals of a save.
[[nodiscard]] Parsed<dsp::UserPresetSlot> parseEqualizerSlot(
    std::string_view body);

}  // namespace api
