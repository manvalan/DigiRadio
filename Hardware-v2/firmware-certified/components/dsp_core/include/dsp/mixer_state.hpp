// uses-cert: stamp-file GOLD B964-8054-DA03-D44E
/// @file
/// Levels, mutes and listened input of the mixer.
#pragma once

#include <array>
#include <expected>

#include "core/profile_ranges.hpp"
#include "core/sound_profile.hpp"
#include "core/unit_ranges.hpp"
#include "dsp/mixer_types.hpp"
#include "dsp/sound_modes.hpp"

namespace dsp {

/// One input.
// uses-cert: stamp GOLD D69E-CCE9-FBCC-2D0C
struct InputStrip {
    /// Its trim.
    core::TrimGain level;
    /// Its mute.
    MuteState mute;

    /// Same strip.
    [[nodiscard]] bool operator==(const InputStrip&) const = default;
};

/// One output.
// uses-cert: stamp GOLD D99B-832E-2D65-C7D8
struct OutputStrip {
    /// Its level.
    core::VolumeLevel level;
    /// Its mute.
    MuteState mute;

    /// Same strip.
    [[nodiscard]] bool operator==(const OutputStrip&) const = default;
};

/// The parts of a state, not yet checked as a whole.
// uses-cert: stamp GOLD C549-4703-22E2-9B5D
struct MixerStateParts {
    /// In the order of MixerInput.
    std::array<InputStrip, kMixerStripCount> inputs;
    /// In the order of MixerOutput.
    std::array<OutputStrip, kMixerStripCount> outputs;
    /// The input routed to the outputs.
    MixerInput listening;

    /// Same parts.
    [[nodiscard]] bool operator==(const MixerStateParts&) const = default;
};

/// A state the program can be in: every level inside the span of its strip,
/// and no strip muted that cannot be.
// uses-cert: stamp GOLD 5024-F275-16AD-BBD7
class MixerState {
public:
    /// The state of those parts, or OutOfRange or NoMute.
    [[nodiscard]] static std::expected<MixerState, MixerRefusal> make(
        const MixerStateParts& parts, const MixerCapabilities& capabilities);

    /// The strip of the input.
    [[nodiscard]] const InputStrip& input(MixerInput input) const;

    /// The strip of the output.
    [[nodiscard]] const OutputStrip& output(MixerOutput output) const;

    /// The input routed to the outputs.
    // uses-cert: stamp GOLD 44A0-5F77-0507-A7CC
    [[nodiscard]] MixerInput listening() const { return parts_.listening; }

    /// All of it, to build the next state from.
    // uses-cert: stamp GOLD A844-B8E8-BDA2-A08A
    [[nodiscard]] const MixerStateParts& parts() const { return parts_; }

    /// This state with another input routed.
    [[nodiscard]] MixerState listeningTo(MixerInput input) const;

    /// Same state.
    [[nodiscard]] bool operator==(const MixerState&) const = default;

private:
    // uses-cert: stamp GOLD 5F7E-681D-FA5E-FEF9
    explicit MixerState(const MixerStateParts& parts) : parts_(parts) {}

    MixerStateParts parts_;
};

}  // namespace dsp
