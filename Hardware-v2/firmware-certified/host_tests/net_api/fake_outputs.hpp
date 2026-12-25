// uses-cert: stamp-file GOLD AA57-401F-A8EA-4877
/// @file
/// A fake of the outputs that records what it is asked.
#pragma once

#include <optional>

#include "api/outputs.hpp"
#include "fake_scene_mixer.hpp"

namespace api_test {

/// Shows the optical output of the factory and keeps what it is asked.
// uses-cert: stamp GOLD 8BBD-3F11-24F6-1DEF
class FakeOutputs final : public api::IOutputs {
public:
    /// Commands and answer.
    SoundRecord record;
    /// The output of the last apply.
    std::optional<dsp::MixerOutput> output;
    /// The change of the last apply.
    std::optional<api::OutputChange> change;

    /// Off, with stages that pass through and no delay.
    // uses-cert: stamp GOLD C9A5-0F8A-1218-6CCA
    [[nodiscard]] api::OutputView view(
        dsp::MixerOutput asked) const override
    {
        api::ImportedStages flat;
        flat.fill({1, 0, 0, 0, 0});
        return {asked, dsp::mixer::OutputPower::Off, flat, {}};
    }

    /// Keeps the output and the change.
    // uses-cert: stamp GOLD 6531-D89A-988E-2599
    [[nodiscard]] std::expected<void, api::SoundRefusal> apply(
        dsp::MixerOutput asked, const api::OutputChange& wanted) override
    {
        output = asked;
        change = wanted;
        return record.answer();
    }
};

}  // namespace api_test
