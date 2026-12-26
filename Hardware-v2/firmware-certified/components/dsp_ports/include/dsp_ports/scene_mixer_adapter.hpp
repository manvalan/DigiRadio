// uses-cert: stamp-file GOLD 919B-53D4-BD07-7E7D
/// @file
/// The v6 mixer of the HTTP layer over the DSP task and the scene slots.
#pragma once

#include <optional>
#include <vector>

#include "api/mixer.hpp"
#include "api/scene_mixer.hpp"
#include "dsp/input_availability.hpp"
#include "dsp_ports/mix_scene_store.hpp"
#include "dsp_ports/sound_desk_call.hpp"

namespace dsp_ports {

/// What the adapter uses. All must outlive it.
// uses-cert: stamp GOLD 8CAD-565E-E2E6-B6B0
struct SceneMixerPortSet {
    DeskLink desk;
    /// Owner of the speaker level, which is the volume.
    api::IMixer& speaker;
    /// The scenes of the user.
    MixSceneStore& scenes;
    /// Which inputs a scene may open.
    const dsp::mixer::IInputAvailability& inputs;
};

// uses-cert: stamp GOLD 4595-2271-C3D9-8312
class SceneMixerAdapter final : public api::IMixerScenes {
public:
    // uses-cert: stamp GOLD 27AD-2D43-B35E-1E21
    explicit SceneMixerAdapter(const SceneMixerPortSet& ports) noexcept
        : ports_(ports) {}

    [[nodiscard]] api::SceneMixerView view() const override;
    [[nodiscard]] api::SceneShelfView scenes() const override;

    /// The speaker level is a volume command, the rest one scene edit. A
    /// refused request changes nothing. A scene, edited or recalled, that
    /// opens an input which may not be used is refused with that input.
    [[nodiscard]] Answer apply(
        std::span<const dsp::mixer::scene::SceneChange> changes) override;

    [[nodiscard]] Answer recall(const dsp::mixer::SceneId& scene) override;
    [[nodiscard]] Answer save(dsp::mixer::UserSceneSlot slot) override;
    [[nodiscard]] Answer clear(dsp::mixer::UserSceneSlot slot) override;

private:
    [[nodiscard]] api::ActiveScene activeOf(
        const dsp::PlayingSound& playing) const;
    [[nodiscard]] std::expected<dsp::mixer::MixScene, api::SoundRefusal>
    sceneOf(const dsp::mixer::SceneId& scene) const;
    [[nodiscard]] core::Level<core::ddB> volume() const;
    [[nodiscard]] Answer moveVolume(core::Level<core::ddB> level);
    [[nodiscard]] Answer editStrips(
        const std::vector<dsp::mixer::scene::SceneChange>& strips,
        core::Level<core::ddB> before);

    SceneMixerPortSet ports_;
};

}  // namespace dsp_ports
