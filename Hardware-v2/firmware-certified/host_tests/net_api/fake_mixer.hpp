// uses-cert: stamp-file GOLD 1E24-FD0F-5B25-22DA
/// @file
/// A fake of the mixer.
#pragma once

#include <optional>
#include <vector>

#include "api/mixer.hpp"
#include "dsp/mixer_capabilities_constants.hpp"
#include "mixer_endpoint_test_constants.hpp"

namespace api_test {

/// The radio listened, Bluetooth lowered, the speaker muted.
// uses-cert: stamp GOLD D26D-2634-7AB2-CCA6
inline dsp::MixerState sampleMixerState()
{
    const auto in = [](core::Level<core::ddB> level) {
        return dsp::InputStrip{
            *core::TrimGain::make(level), dsp::MuteState::Passing};
    };
    const auto out = [](core::Level<core::ddB> level, dsp::MuteState mute) {
        return dsp::OutputStrip{*core::VolumeLevel::make(level), mute};
    };
    return *dsp::MixerState::make(
        {{in(kZeroDeciDb), in(kLoweredDeciDb), in(kZeroDeciDb)},
         {out(kSpeakerDeciDb, dsp::MuteState::Muted),
          out(kZeroDeciDb, dsp::MuteState::Passing),
          out(kZeroDeciDb, dsp::MuteState::Passing)},
         dsp::MixerInput::Radio},
        dsp::kProgramV51Mixer);
}

/// Shows the sample state, keeps what it is asked and answers as told.
// uses-cert: stamp GOLD D254-7042-E1EB-43D6
class FakeMixer final : public api::IMixer {
public:
    /// Refusal every change answers, when set.
    std::optional<dsp::MixerRefusal> refusal;
    /// The changes of the last request.
    std::vector<dsp::MixerChange> asked;
    /// Requests of change.
    int applied = 0;

    /// The sample.
    // uses-cert: stamp GOLD 1D3E-EDAD-01E2-E268
    [[nodiscard]] api::MixerView view() const override
    {
        return {sampleMixerState(), dsp::kProgramV51Mixer};
    }

    /// Keeps the changes.
    // uses-cert: stamp GOLD FDFE-BD83-DA51-1A9D
    [[nodiscard]] std::expected<void, dsp::MixerRefusal> apply(
        std::span<const dsp::MixerChange> changes) override
    {
        ++applied;
        asked.assign(changes.begin(), changes.end());
        if (refusal) {
            return std::unexpected(*refusal);
        }
        return {};
    }
};

}  // namespace api_test
