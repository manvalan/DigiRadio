// uses-cert: stamp-file GOLD 2257-1FFC-B1CB-6310
/// @file
/// The scenes the radio ships with.
#pragma once

#include "dsp/mix_scene.hpp"
#include "dsp/scene_id.hpp"

namespace dsp::mixer {

/// The factory scene: its inputs at unity, the others closed, nothing muted,
/// every output at unity in stereo and the optical one off.
[[nodiscard]] MixScene factoryScene(FactoryScene which);

}  // namespace dsp::mixer
