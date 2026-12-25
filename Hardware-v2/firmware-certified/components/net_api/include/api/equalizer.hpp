// uses-cert: stamp-file GOLD 2FF0-71D5-305D-C0D3
/// @file
/// Port through which the HTTP layer reaches the v6 equalizer.
#pragma once

#include <array>
#include <expected>
#include <optional>

#include "api/sound_refusals.hpp"
#include "dsp/eq_preset.hpp"
#include "dsp/headroom_rule.hpp"
#include "dsp/preset_constants.hpp"

namespace api {

/// The preset that plays; empty for a curve of its own.
using ActivePreset = std::optional<dsp::PresetId>;

/// The equalizer as it is now.
// uses-cert: stamp GOLD C853-51D5-83F3-5E05
struct EqualizerView {
    /// Where the curve comes from.
    ActivePreset active;
    /// The curve that plays.
    dsp::EqCurve curve;
    /// The largest boost of that curve.
    dsp::mixer::EqBoost boost;
    /// The names saved in the slots of the user; empty slots have none.
    std::array<std::optional<dsp::PresetName>, dsp::kUserPresetCount> user;
};

/// The v6 equalizer and its presets. No call switches the analog supply on,
/// every call answers within kPortReplyTimeoutMs and a refused one changes
/// nothing.
// uses-cert: stamp GOLD B6D3-FEC2-0BE0-9B90
class IEqualizer {
public:
    /// Lets the concrete port release its resources.
    virtual ~IEqualizer() = default;

    /// The equalizer now. It always answers and changes nothing.
    [[nodiscard]] virtual EqualizerView view() const = 0;

    /// Plays a preset; UnknownPreset for an empty slot.
    [[nodiscard]] virtual std::expected<void, SoundRefusal> recall(
        const dsp::PresetId& preset) = 0;

    /// Plays a curve of its own.
    [[nodiscard]] virtual std::expected<void, SoundRefusal> shape(
        const dsp::EqCurve& curve) = 0;

    /// Saves the curve that plays in a slot of the user, with that name.
    [[nodiscard]] virtual std::expected<void, SoundRefusal> save(
        dsp::UserPresetSlot slot, const dsp::PresetName& name) = 0;

    /// Empties a slot; UnknownPreset when it is empty.
    [[nodiscard]] virtual std::expected<void, SoundRefusal> clear(
        dsp::UserPresetSlot slot) = 0;
};

}  // namespace api
