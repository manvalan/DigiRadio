// uses-cert: stamp-file GOLD D7B8-60C8-F9C3-9CBA
/// @file
/// What the changes of one request do to a v6 scene. Pure: nothing is
/// written.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "dsp/headroom_rule.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/scene_change.hpp"
#include "dsp/scene_step.hpp"

namespace dsp::mixer::scene {

/// Why the changes of a request are refused.
enum class SceneRefusal : std::uint8_t {
    /// An output other than the optical one was to be switched off.
    OutputAlwaysOn,
    /// The speaker was to go above its ceiling.
    AboveSpeakerCeiling,
};

/// What accepted changes give.
// uses-cert: stamp GOLD 366A-6A15-CFAB-C589
struct SceneOutcome {
    /// The scene after them.
    MixScene scene;
    /// What to do on the program, in order.
    std::vector<SceneStep> steps;
};

/// The rules of a request.
// uses-cert: stamp GOLD 92C2-A9EB-8DD7-E2FE
class SceneRules {
public:
    /// The outcome of all the changes of one request, or the refusal of the
    /// first that cannot be made; then none of them is.
    [[nodiscard]] static std::expected<SceneOutcome, SceneRefusal> apply(
        const MixScene& scene, std::span<const SceneChange> changes,
        EqBoost boost);
};

}  // namespace dsp::mixer::scene
