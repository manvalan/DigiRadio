// uses-cert: stamp-file GOLD 79C6-7C8E-37CC-86B7
/// @file
/// What a change of the mixer does on the program. Pure: nothing is written.
#pragma once

#include <expected>
#include <span>
#include <variant>
#include <vector>

#include "dsp/audio_command.hpp"
#include "dsp/mixer_change.hpp"
#include "dsp/mixer_state.hpp"

namespace dsp {

/// One thing to do on the program, as a command that exists.
using MixerAction = std::variant<SetSourceTrim, Mute, Unmute, SetVolumeDb,
    SetOutputMute>;

/// What accepted changes give.
// uses-cert: stamp GOLD 4B10-10B5-C63C-A1E1
struct MixerOutcome {
    /// The state after them.
    MixerState state;
    /// What to do, in order: the mutes and the lowerings, then the openings
    /// and the raisings, each in the order asked. Whoever stops at a refused
    /// opening has so closed all that was to close.
    std::vector<MixerAction> actions;
};

/// The rules under the capabilities of one program.
// uses-cert: stamp GOLD 9070-F710-92D4-2338
class MixerRules {
public:
    /// The capabilities must outlive this object.
    // uses-cert: stamp GOLD EE13-F27E-1D04-F39D
    explicit MixerRules(const MixerCapabilities& capabilities) noexcept
        : capabilities_(capabilities) {}

    /// The outcome of all the changes of one request, or the refusal of the
    /// first that cannot be made; then none of them is.
    /// Precondition: at most one level and at most one mute for each strip.
    /// Each action is judged, to close before it opens, against the state
    /// before the request; the codec keeps this by refusing a body that
    /// lists a strip twice.
    [[nodiscard]] std::expected<MixerOutcome, MixerRefusal> apply(
        const MixerState& state, std::span<const MixerChange> changes) const;

private:
    // uses-cert: stamp GOLD 1CE9-B391-E859-7E39
    struct Draft {
        MixerStateParts parts;
        std::vector<MixerAction> actions;
    };

    [[nodiscard]] std::expected<void, MixerRefusal> take(
        Draft& draft, const mixer::SetInputLevel& wanted) const;
    [[nodiscard]] std::expected<void, MixerRefusal> take(
        Draft& draft, const mixer::SetInputMute& wanted) const;
    [[nodiscard]] std::expected<void, MixerRefusal> take(
        Draft& draft, const mixer::SetOutputLevel& wanted) const;
    [[nodiscard]] std::expected<void, MixerRefusal> take(
        Draft& draft, const mixer::SetOutputMute& wanted) const;

    const MixerCapabilities& capabilities_;
};

/// The state and the action once another input is routed: a muted input
/// keeps the source closed, any other opens it. It does not route.
[[nodiscard]] MixerOutcome afterListenedChanged(
    const MixerState& state, MixerInput now);

}  // namespace dsp
