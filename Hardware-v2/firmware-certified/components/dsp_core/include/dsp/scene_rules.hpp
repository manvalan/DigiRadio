// uses-cert: stamp-file GOLD B523-BB08-10A0-BEC7
/// @file
/// What the changes of one request do to a v6 scene. Pure: nothing is
/// written.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <variant>
#include <vector>

#include "dsp/headroom_rule.hpp"
#include "dsp/input_availability.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/scene_change.hpp"
#include "dsp/scene_step.hpp"

namespace dsp::mixer::scene {

/// An output other than the optical one was to be switched off.
// uses-cert: stamp GOLD 91F9-B85C-27C6-BC89
struct OutputAlwaysOn {
    /// Same refusal.
    [[nodiscard]] bool operator==(const OutputAlwaysOn&) const = default;
};

/// An input that may not be used was to be opened or raised.
// uses-cert: stamp GOLD 9F8D-4C85-8B6A-D5EF
struct InputNotSelectable {
    /// Which one.
    MixerInput input;

    /// Same refusal.
    [[nodiscard]] bool operator==(const InputNotSelectable&) const = default;
};

/// Why the changes of a request are refused.
using SceneRefusal = std::variant<OutputAlwaysOn, InputNotSelectable>;

/// What accepted changes give.
// uses-cert: stamp GOLD 366A-6A15-CFAB-C589
struct SceneOutcome {
    /// The scene after them.
    MixScene scene;
    /// What to do on the program, in order.
    std::vector<SceneStep> steps;
};

/// The rules of a request.
// uses-cert: stamp GOLD CE90-7FA3-ADBB-D393
class SceneRules {
public:
    /// The outcome of all the changes of one request, or the refusal of the
    /// first that cannot be made; then none of them is.
    [[nodiscard]] static std::expected<SceneOutcome, SceneRefusal> apply(
        const MixScene& scene, std::span<const SceneChange> changes,
        EqBoost boost, const IInputAvailability& inputs);

    /// Whether `next` may follow `scene`: it opens or raises no input that
    /// may not be used. Closing, muting and lowering one stay allowed.
    [[nodiscard]] static std::expected<void, SceneRefusal> admits(
        const MixScene& scene, const MixScene& next,
        const IInputAvailability& inputs);
};

}  // namespace dsp::mixer::scene
