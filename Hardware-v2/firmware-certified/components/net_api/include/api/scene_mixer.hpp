// uses-cert: stamp-file GOLD F387-C65B-0F85-EC08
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

/// The v6 mixer and its scenes. No call switches the analog supply on, and
/// every call answers within kPortReplyTimeoutMs. A call that is refused
/// changes nothing: a scene is never applied in part.
// uses-cert: stamp GOLD BC31-666A-B198-D368
class IMixerScenes {
public:
    /// Lets the concrete port release its resources.
    virtual ~IMixerScenes() = default;

    /// The mixer now. It always answers and changes nothing.
    [[nodiscard]] virtual SceneMixerView view() const = 0;

    /// The scenes now. It always answers and changes nothing.
    [[nodiscard]] virtual SceneShelfView scenes() const = 0;

    /// Makes all the changes or none.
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
