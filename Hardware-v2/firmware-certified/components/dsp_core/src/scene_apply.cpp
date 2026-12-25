// uses-cert: stamp-file GOLD 9C79-634F-A7CA-77B6
/// @file
/// Applying a scene keeps the power of the outputs.

#include "dsp/scene_apply.hpp"

#include <cstddef>

namespace dsp::mixer::scene {

// uses-cert: stamp GOLD 9CD2-B321-D5AE-F598
MixScene appliedOver(const MixScene& current, const MixScene& applied)
{
    MixSceneParts parts = applied.parts();
    for (std::size_t at = 0; at < parts.outputs.size(); ++at) {
        parts.outputs[at].power = current.parts().outputs[at].power;
    }
    // The powers are those of a scene, so the parts are one too.
    return *MixScene::make(parts);
}

}  // namespace dsp::mixer::scene
