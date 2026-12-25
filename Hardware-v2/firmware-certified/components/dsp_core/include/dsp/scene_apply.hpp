// uses-cert: stamp-file GOLD 11D0-A7D6-820E-0488
/// @file
/// What is played when a stored or factory scene is applied. Pure.
#pragma once

#include "dsp/mix_scene.hpp"

namespace dsp::mixer::scene {

/// The scene to play when `applied` is applied over `current`: every strip
/// of `applied`, but each output keeps the power it has. Only the command of
/// the outputs switches a power; the one a scene holds is not applied.
[[nodiscard]] MixScene appliedOver(const MixScene& current,
                                   const MixScene& applied);

}  // namespace dsp::mixer::scene
