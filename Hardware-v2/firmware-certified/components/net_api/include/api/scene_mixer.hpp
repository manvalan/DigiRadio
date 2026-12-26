// uses-cert: stamp-file GOLD 945E-8F15-744A-4987
/// @file
/// Port through which the HTTP layer reaches the v6 mixer and its scenes.
#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "api/sound_refusals.hpp"
#include "api/sound_v6_constants.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/scene_change.hpp"
#include "dsp/scene_id.hpp"

namespace api {

/// The scene that plays; empty when the strips moved since one was applied.
using ActiveScene = std::optional<dsp::mixer::SceneId>;

/// Whether a slot of the user holds something.
enum class SlotUse : std::uint8_t { Empty, Used };

/// The v6 mixer as it is now.
// uses-cert: stamp GOLD 7793-809D-80F8-B4C6
struct SceneMixerView {
    /// Every strip; the level of the speaker is that of the volume.
    dsp::mixer::MixScene scene;
    /// Where the strips come from.
    ActiveScene active;
    /// Room kept ahead of the sum.
    dsp::mixer::Headroom headroom;
    /// The input listened to.
    dsp::MixerInput listening;
};

/// The scenes there are.
// uses-cert: stamp GOLD CA44-5009-F3CB-9739
struct SceneShelfView {
    /// The one that plays.
    ActiveScene active;
    /// The slots of the user, from the first.
    std::array<SlotUse, kUserSceneCount> user;
};

/// The v6 mixer and its scenes. No call switches the analog supply on. A call
/// that is refused changes nothing, and a scene is never applied in part; the
/// one exception is apply() over a held sound, which makes what closes.
// uses-cert: stamp GOLD 3532-1489-3C9E-84F8
class IMixerScenes {
public:
    /// Lets the concrete port release its resources.
    virtual ~IMixerScenes() = default;

    /// The mixer now. It always answers and changes nothing.
    [[nodiscard]] virtual SceneMixerView view() const = 0;

    /// The scenes now. It always answers and changes nothing.
    [[nodiscard]] virtual SceneShelfView scenes() const = 0;

    /// Makes all the changes or none. While the sound is held a request that
    /// would also open or raise it has what only mutes, lowers or switches
    /// off made, and is answered with its Held value.
    [[nodiscard]] virtual std::expected<void, SoundRefusal> apply(
        std::span<const dsp::mixer::scene::SceneChange> changes) = 0;

    /// Applies a scene; UnknownScene for an empty slot.
    [[nodiscard]] virtual std::expected<void, SoundRefusal> recall(
        const dsp::mixer::SceneId& scene) = 0;

    /// Saves the strips that play in a slot of the user.
    [[nodiscard]] virtual std::expected<void, SoundRefusal> save(
        dsp::mixer::UserSceneSlot slot) = 0;

    /// Empties a slot; UnknownScene when it is empty.
    [[nodiscard]] virtual std::expected<void, SoundRefusal> clear(
        dsp::mixer::UserSceneSlot slot) = 0;
};

}  // namespace api
