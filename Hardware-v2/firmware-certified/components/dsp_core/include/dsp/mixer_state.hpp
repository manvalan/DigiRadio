// uses-cert: stamp-file GOLD 6A80-A77B-30F4-6AAA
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
// uses-cert: stamp GOLD 4F25-9A33-007C-8201
struct InputStrip {
    /// Its trim.
    core::TrimGain level;
    /// Its mute.
    MuteState mute;

    /// Same strip.
    [[nodiscard]] bool operator==(const InputStrip&) const = default;
};

/// One output.
// uses-cert: stamp GOLD 449E-0ADE-669F-989C
struct OutputStrip {
    /// Its level.
    core::VolumeLevel level;
    /// Its mute.
    MuteState mute;

    /// Same strip.
    [[nodiscard]] bool operator==(const OutputStrip&) const = default;
};

/// The parts of a state, not yet checked as a whole.
// uses-cert: stamp GOLD DFC8-4B43-49FA-3A69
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
// uses-cert: stamp GOLD 00AC-ACB8-2BB9-F8C9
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
    // uses-cert: stamp GOLD 05EB-EAD3-45BE-C4A9
    [[nodiscard]] MixerInput listening() const { return parts_.listening; }

    /// All of it, to build the next state from.
    // uses-cert: stamp GOLD 6DFC-D733-2BE3-7278
    [[nodiscard]] const MixerStateParts& parts() const { return parts_; }

    /// This state with another input routed.
    [[nodiscard]] MixerState listeningTo(MixerInput input) const;

    /// Same state.
    [[nodiscard]] bool operator==(const MixerState&) const = default;

private:
    // uses-cert: stamp GOLD 052A-926F-0B02-AF4B
    explicit MixerState(const MixerStateParts& parts) : parts_(parts) {}

    MixerStateParts parts_;
};

}  // namespace dsp
