// uses-cert: stamp-file GOLD 9EA8-0E8B-E2EB-08F3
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
// uses-cert: stamp GOLD FA3E-8110-215E-D319
struct MixerOutcome {
    /// The state after them.
    MixerState state;
    /// What to do, in order.
    std::vector<MixerAction> actions;
};

/// The rules under the capabilities of one program.
// uses-cert: stamp GOLD F523-EBC3-12D6-BF24
class MixerRules {
public:
    /// The capabilities must outlive this object.
    // uses-cert: stamp GOLD 2BB2-FEC2-8FDA-D435
    explicit MixerRules(const MixerCapabilities& capabilities) noexcept
        : capabilities_(capabilities) {}

    /// The outcome of all the changes of one request, or the refusal of the
    /// first that cannot be made; then none of them is.
    [[nodiscard]] std::expected<MixerOutcome, MixerRefusal> apply(
        const MixerState& state, std::span<const MixerChange> changes) const;

private:
    // uses-cert: stamp GOLD 9FB8-2D78-5DED-0D2A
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
