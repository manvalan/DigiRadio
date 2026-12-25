// uses-cert: stamp-file GOLD 7129-6FFA-A82B-220D
/// @file
/// A fake of the v6 equalizer that records what it is asked.
#pragma once

#include <optional>

#include "api/equalizer.hpp"
#include "dsp/factory_presets.hpp"
#include "fake_scene_mixer.hpp"

namespace api_test {

/// Shows the factory Neutral and keeps what it is asked.
// uses-cert: stamp GOLD D9E1-56CF-E426-D098
class FakeEqualizer final : public api::IEqualizer {
public:
    /// Commands and answer.
    SoundRecord record;
    /// The preset of the last recall.
    std::optional<dsp::PresetId> recalled;
    /// The curve of the last shape.
    std::optional<dsp::EqCurve> shaped;
    /// The slot of the last save.
    std::optional<dsp::UserPresetSlot> saved;
    /// The name of the last save.
    std::optional<dsp::PresetName> name;
    /// The slot of the last clear.
    std::optional<dsp::UserPresetSlot> cleared;

    /// The factory Neutral and no user preset.
    // uses-cert: stamp GOLD 7B1B-884F-3F47-E729
    [[nodiscard]] api::EqualizerView view() const override
    {
        const auto neutral = dsp::FactoryPreset::Neutral;
        return {neutral, dsp::factoryCurve(neutral),
                dsp::mixer::EqBoost::fixed(core::Level<core::ddB>{0}), {}};
    }

    /// Keeps the preset.
    // uses-cert: stamp GOLD D911-5FAF-8FA9-4977
    [[nodiscard]] std::expected<void, api::SoundRefusal> recall(
        const dsp::PresetId& preset) override
    {
        recalled = preset;
        return record.answer();
    }

    /// Keeps the curve.
    // uses-cert: stamp GOLD 1E4D-D792-FBDC-E940
    [[nodiscard]] std::expected<void, api::SoundRefusal> shape(
        const dsp::EqCurve& curve) override
    {
        shaped = curve;
        return record.answer();
    }

    /// Keeps the slot and the name.
    // uses-cert: stamp GOLD 1BE0-11AB-59CF-5B10
    [[nodiscard]] std::expected<void, api::SoundRefusal> save(
        dsp::UserPresetSlot slot, const dsp::PresetName& asked) override
    {
        saved = slot;
        name = asked;
        return record.answer();
    }

    /// Keeps the slot.
    // uses-cert: stamp GOLD 97AD-6C38-C9C0-A88F
    [[nodiscard]] std::expected<void, api::SoundRefusal> clear(
        dsp::UserPresetSlot slot) override
    {
        cleared = slot;
        return record.answer();
    }
};

}  // namespace api_test
