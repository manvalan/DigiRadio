// uses-cert: stamp-file GOLD DFDB-0629-BD9C-9B2A
/// @file
/// What the start keeps of a stored scene the inputs do not admit.

#include "dsp/start_admission.hpp"

#include <cstddef>
#include <variant>

namespace dsp::mixer {

// uses-cert: stamp GOLD 1D0A-E7AD-DBC6-4A81
MixScene inputsClosed(MixScene scene)
{
    for (std::size_t at = 0; at < kMixerStripCount; ++at) {
        const auto input = static_cast<MixerInput>(at);
        InputStrip strip = scene.input(input);
        strip.level = kClosedChannel;
        scene = scene.withInput(input, strip);
    }
    return scene;
}

namespace {

/// `so_far` with that input closed.
// uses-cert: stamp GOLD 69CF-B173-6F14-F6A5
Admitted closing(Admitted so_far, MixerInput input)
{
    InputStrip strip = so_far.scene.input(input);
    strip.level = kClosedChannel;
    so_far.scene = so_far.scene.withInput(input, strip);
    so_far.withheld = so_far.withheld.value_or(StartHold{input});
    return so_far;
}

}  // namespace

// uses-cert: stamp GOLD 84AF-9A1F-05BA-BCC5
Admitted afterRefusal(
    const Admitted& so_far, const scene::SceneRefusal& refusal)
{
    if (const auto* named =
            std::get_if<scene::InputNotSelectable>(&refusal)) {
        return closing(so_far, named->input);
    }
    return {inputsClosed(so_far.scene), StartHold{SceneRefused{}},
            Hearing::Nothing};
}

// uses-cert: stamp GOLD 87DA-2463-5566-1CDC
MixScene startStrips(const Admitted& admitted, const MixScene& through)
{
    return admitted.hearing == Hearing::Nothing ? admitted.scene : through;
}

}  // namespace dsp::mixer
