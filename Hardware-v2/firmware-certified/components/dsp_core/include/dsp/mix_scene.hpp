// uses-cert: stamp-file GOLD 318A-3A7F-5163-BA52
/// @file
/// Levels, mutes, routing and power of every strip of the v6 mixer.
#pragma once

#include <array>
#include <cstdint>
#include <expected>

#include "core/bounded.hpp"
#include "dsp/mix_scene_constants.hpp"
#include "dsp/mix_strips.hpp"
#include "dsp/mixer_types.hpp"

namespace dsp::mixer {

/// Why a scene is refused.
enum class SceneError : std::uint8_t {
    /// An output other than the optical one was switched off.
    OutputAlwaysOn,
};

/// A count of open inputs.
using OpenInputCount = core::Bounded<std::uint8_t, OpenInputRange>;

/// The parts of a scene, not yet checked as a whole.
// uses-cert: stamp GOLD D8D6-07A4-34E1-1ECA
struct MixSceneParts {
    /// In the order of MixerInput.
    std::array<InputStrip, kMixerStripCount> inputs;
    /// In the order of MixerOutput.
    std::array<OutputStrip, kMixerStripCount> outputs;

    /// Same parts.
    [[nodiscard]] bool operator==(const MixSceneParts&) const = default;
};

/// A scene the mixer can play: only the optical output may be off.
// uses-cert: stamp GOLD 90CE-A611-CE7A-58A3
class MixScene {
public:
    /// The scene of those parts, or why they are refused.
    [[nodiscard]] static std::expected<MixScene, SceneError> make(
        const MixSceneParts& parts);

    /// The strip of the input.
    [[nodiscard]] const InputStrip& input(MixerInput input) const;

    /// The strip of the output.
    [[nodiscard]] const OutputStrip& output(MixerOutput output) const;

    /// All of it, to build another scene from.
    // uses-cert: stamp GOLD 6F4D-7282-B5C9-46AC
    [[nodiscard]] const MixSceneParts& parts() const { return parts_; }

    /// This scene with another input strip.
    [[nodiscard]] MixScene withInput(MixerInput input,
                                     const InputStrip& strip) const;

    /// This scene with another output strip, unless it breaks the rule.
    [[nodiscard]] std::expected<MixScene, SceneError> withOutput(
        MixerOutput output, const OutputStrip& strip) const;

    /// How many inputs are heard: neither muted nor closed.
    [[nodiscard]] OpenInputCount openInputs() const;

    /// Same scene.
    [[nodiscard]] bool operator==(const MixScene&) const = default;

private:
    // uses-cert: stamp GOLD 8FEB-5C2A-8422-65AC
    explicit MixScene(const MixSceneParts& parts) : parts_(parts) {}

    MixSceneParts parts_;
};

}  // namespace dsp::mixer
