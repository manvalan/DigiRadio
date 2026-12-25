// uses-cert: stamp-file GOLD 0EBC-CBE8-A742-20A8
/// @file
/// A fake of the outputs that records what it is asked.
#pragma once

#include <optional>

#include "api/outputs.hpp"
#include "fake_scene_mixer.hpp"

namespace api_test {

/// Shows the outputs of the factory and keeps what it is asked.
// uses-cert: stamp GOLD 295B-9412-A88D-ACC2
class FakeOutputs final : public api::IOutputs {
public:
    /// Commands and answer.
    SoundRecord record;
    /// The output of the last apply.
    std::optional<dsp::MixerOutput> output;
    /// The change of the last apply.
    std::optional<api::OutputChange> change;

    /// As the factory leaves it: only the optical one off, flat, no delay.
    // uses-cert: stamp GOLD 2B80-46E5-68C8-6FCB
    [[nodiscard]] api::OutputView view(
        dsp::MixerOutput asked) const override
    {
        api::ImportedStages flat;
        flat.fill({1, 0, 0, 0, 0});
        const auto power = asked == dsp::MixerOutput::Toslink
            ? dsp::mixer::OutputPower::Off
            : dsp::mixer::OutputPower::On;
        return {asked, power, flat, {}};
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
