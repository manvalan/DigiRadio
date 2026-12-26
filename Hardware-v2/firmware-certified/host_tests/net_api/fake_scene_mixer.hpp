// uses-cert: stamp-file GOLD 0585-ED8E-FAAF-C5E1
/// @file
/// A fake of the v6 mixer that records what it is asked.
#pragma once

#include <optional>
#include <vector>

#include "api/scene_mixer.hpp"
#include "dsp/factory_scenes.hpp"

namespace api_test {

/// What a fake of a v6 port was asked and what it answers.
// uses-cert: stamp GOLD 6EBB-B8BB-97A2-02A7
struct SoundRecord {
    /// Refusal every command answers, when set.
    std::optional<api::SoundRefusal> refusal;
    /// Commands received.
    int commands = 0;

    /// Counts one command and answers it.
    // uses-cert: stamp GOLD F4A6-2802-52D7-A45E
    std::expected<void, api::SoundRefusal> answer()
    {
        ++commands;
        if (refusal) {
            return std::unexpected(*refusal);
        }
        return {};
    }
};

/// Shows the factory Radio and keeps what it is asked.
// uses-cert: stamp GOLD 9897-47A0-C626-EDD2
class FakeSceneMixer final : public api::IMixerScenes {
public:
    /// Commands and answer.
    SoundRecord record;
    /// The changes of the last apply.
    std::vector<dsp::mixer::scene::SceneChange> changes;
    /// The scene of the last recall.
    std::optional<dsp::mixer::SceneId> recalled;
    /// The slot of the last save.
    std::optional<dsp::mixer::UserSceneSlot> saved;
    /// The slot of the last clear.
    std::optional<dsp::mixer::UserSceneSlot> cleared;

    /// The factory Radio.
    // uses-cert: stamp GOLD F101-EDCC-F66C-FA40
    [[nodiscard]] api::SceneMixerView view() const override
    {
        const auto radio = dsp::mixer::FactoryScene::Radio;
        return {dsp::mixer::factoryScene(radio), radio,
                dsp::mixer::Headroom::fixed(dsp::mixer::kUnityLevel),
                dsp::MixerInput::Radio};
    }

    /// The factory Radio and no user scene.
    // uses-cert: stamp GOLD 05E2-1675-204E-2780
    [[nodiscard]] api::SceneShelfView scenes() const override
    {
        return {dsp::mixer::FactoryScene::Radio, {}};
    }

    /// Keeps the changes.
    // uses-cert: stamp GOLD A675-8349-DF46-6026
    [[nodiscard]] std::expected<void, api::SoundRefusal> apply(
        std::span<const dsp::mixer::scene::SceneChange> asked) override
    {
        changes.assign(asked.begin(), asked.end());
        return record.answer();
    }

    /// Keeps the scene.
    // uses-cert: stamp GOLD D7E1-61A4-EBE1-EE1B
    [[nodiscard]] std::expected<void, api::SoundRefusal> recall(
        const dsp::mixer::SceneId& scene) override
    {
        recalled = scene;
        return record.answer();
    }

    /// Keeps the slot.
    // uses-cert: stamp GOLD BEF3-73FC-58BA-A10C
    [[nodiscard]] std::expected<void, api::SoundRefusal> save(
        dsp::mixer::UserSceneSlot slot) override
    {
        saved = slot;
        return record.answer();
    }

    /// Keeps the slot.
    // uses-cert: stamp GOLD 7224-5979-3215-9CFD
    [[nodiscard]] std::expected<void, api::SoundRefusal> clear(
        dsp::mixer::UserSceneSlot slot) override
    {
        cleared = slot;
        return record.answer();
    }
};

}  // namespace api_test
