// uses-cert: stamp-file GOLD B51C-A384-10F9-0A82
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

/// The first input of the scene that is not closed.
// uses-cert: stamp GOLD 0374-647D-5187-4675
std::optional<MixerInput> firstOpen(const MixScene& scene)
{
    for (std::size_t at = 0; at < kMixerStripCount; ++at) {
        const auto input = static_cast<MixerInput>(at);
        if (!isClosed(scene.input(input).level)) {
            return input;
        }
    }
    return std::nullopt;
}

/// `so_far` with that input closed.
// uses-cert: stamp GOLD 7DD3-F5B3-E661-FC3D
Admitted closing(Admitted so_far, MixerInput input)
{
    InputStrip strip = so_far.scene.input(input);
    strip.level = kClosedChannel;
    so_far.scene = so_far.scene.withInput(input, strip);
    so_far.withheld = so_far.withheld.value_or(input);
    return so_far;
}

}  // namespace

// uses-cert: stamp GOLD C95A-0C66-82C0-2BAC
Admitted afterRefusal(
    const Admitted& so_far, const scene::SceneRefusal& refusal)
{
    if (const auto* named =
            std::get_if<scene::InputNotSelectable>(&refusal)) {
        return closing(so_far, named->input);
    }
    const auto withheld = so_far.withheld ? so_far.withheld
                                          : firstOpen(so_far.scene);
    return {inputsClosed(so_far.scene), withheld, Hearing::Nothing};
}

// uses-cert: stamp GOLD 87DA-2463-5566-1CDC
MixScene startStrips(const Admitted& admitted, const MixScene& through)
{
    return admitted.hearing == Hearing::Nothing ? admitted.scene : through;
}

}  // namespace dsp::mixer
