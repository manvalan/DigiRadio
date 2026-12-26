// uses-cert: stamp-file GOLD 2311-819F-7E57-95A7
/// @file
/// What the start keeps of a stored scene the inputs do not admit. Pure.
#pragma once

#include <optional>

#include "dsp/mix_scene.hpp"
#include "dsp/mixer_types.hpp"
#include "dsp/scene_rules.hpp"

namespace dsp::mixer {

/// Whether the start may still open the input of the saved source.
enum class Hearing { SavedSource, Nothing };

/// The stored strips with what may not be used closed.
// uses-cert: stamp GOLD EFA0-0014-A501-CFEF
struct Admitted {
    /// The strips so far.
    MixScene scene;
    /// The first input closed, if any.
    std::optional<MixerInput> withheld{};
    /// After `Nothing` the rules are not asked again.
    Hearing hearing = Hearing::SavedSource;
};

/// `scene` with every input closed, its mutes kept.
[[nodiscard]] MixScene inputsClosed(MixScene scene);

/// `so_far` after that refusal of the rules. The input a rule names is
/// closed. Any other refusal names nothing to close: every input is closed,
/// the first that was open counts as kept closed, and nothing is heard.
[[nodiscard]] Admitted afterRefusal(
    const Admitted& so_far, const scene::SceneRefusal& refusal);

/// The strips to start with: `through`, which opens the saved source, or
/// only what was admitted when nothing may be heard.
[[nodiscard]] MixScene startStrips(
    const Admitted& admitted, const MixScene& through);

}  // namespace dsp::mixer
