// uses-cert: stamp-file GOLD 2AB3-D049-D172-51A8
/// @file
/// The rules of the mixer.

#include "dsp/mixer_rules.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "dsp/mixer_inputs.hpp"

namespace dsp {

namespace {

/// Whether a strip of that capability can move to the level.
// uses-cert: stamp GOLD 6E0B-68BF-8666-E611
std::expected<void, MixerRefusal> checkLevel(
    const StripCapability& capability, core::Level<core::ddB> level)
{
    if (capability.level == LevelKind::Fixed) {
        return std::unexpected(MixerRefusal::FixedLevel);
    }
    const LevelSpan& span = capability.span;
    if (level < span.lowest || span.highest < level) {
        return std::unexpected(MixerRefusal::OutOfRange);
    }
    return {};
}

/// Whether a strip of that capability can be muted.
// uses-cert: stamp GOLD C10B-DF6A-A0FA-81C9
std::expected<void, MixerRefusal> checkMute(const StripCapability& capability)
{
    if (capability.mute == MuteKind::Unavailable) {
        return std::unexpected(MixerRefusal::NoMute);
    }
    return {};
}

/// The level in dB, the unit of the commands.
// uses-cert: stamp GOLD 4520-20F1-4481-2251
double decibelsOf(core::Level<core::ddB> level)
{
    using Tenth = core::ddB::Scale;
    return static_cast<double>(level.value() * Tenth::num) / Tenth::den;
}

/// The trim command of an input at a level.
// uses-cert: stamp GOLD 8F2D-14CA-35A3-EA36
std::expected<SetSourceTrim, MixerRefusal> trimOf(
    MixerInput input, core::Level<core::ddB> level)
{
    const auto gain = TrimGain::make(decibelsOf(level));
    if (!gain) {
        return std::unexpected(MixerRefusal::OutOfRange);
    }
    return SetSourceTrim{trimInputOf(input), *gain};
}

/// Whether an action only mutes or lowers the state it starts from.
// uses-cert: stamp GOLD 0DC1-F327-B5DF-1C7B
struct Closes {
    /// The state before the request.
    const MixerStateParts& before;

    /// The source mute closes.
    // uses-cert: stamp GOLD 451D-3FB5-6C4E-575B
    bool operator()(const Mute& /*wanted*/) const { return true; }

    /// Its end opens.
    // uses-cert: stamp GOLD 6FE1-9C7E-8B89-8B0A
    bool operator()(const Unmute& /*wanted*/) const { return false; }

    /// The output mute closes when it mutes.
    // uses-cert: stamp GOLD CAB3-083C-C508-86FB
    bool operator()(const SetOutputMute& wanted) const
    {
        return wanted.state == MuteState::Muted;
    }

    /// A trim closes when it lowers its input.
    // uses-cert: stamp GOLD 5CA1-7D69-2D6F-5DA7
    bool operator()(const SetSourceTrim& wanted) const
    {
        const auto& held = before.inputs[std::to_underlying(wanted.input)];
        return wanted.gain.decibels() < decibelsOf(held.level.value());
    }

    /// A volume closes when it lowers the speaker.
    // uses-cert: stamp GOLD A800-A0D4-5599-3A0D
    bool operator()(const SetVolumeDb& wanted) const
    {
        const auto& speaker = before.outputs[
            std::to_underlying(MixerOutput::BtSpeaker)];
        return wanted.db < decibelsOf(speaker.level.value());
    }
};

static_assert(std::to_underlying(TrimInput::Esp32)
                  == std::to_underlying(MixerInput::Esp32),
              "a trimmed input and its strip share their value");

/// Every action, what closes first; each group keeps its order.
// uses-cert: stamp GOLD BCD9-4F04-317B-C0B8
std::vector<MixerAction> closingFirst(
    std::vector<MixerAction> actions, const MixerStateParts& before)
{
    std::ranges::stable_partition(actions,
        [&before](const MixerAction& action) {
            return std::visit(Closes{before}, action);
        });
    return actions;
}

/// The source mute as that state of the listened input wants it.
// uses-cert: stamp GOLD AC63-AC6F-CA29-80B9
MixerAction sourceMuteFor(MuteState mute)
{
    if (mute == MuteState::Muted) {
        return Mute{};
    }
    return Unmute{};
}

}  // namespace

// uses-cert: stamp GOLD A3A6-71BE-448C-6C39
std::expected<MixerOutcome, MixerRefusal> MixerRules::apply(
    const MixerState& state, std::span<const MixerChange> changes) const
{
    Draft draft{state.parts(), {}};
    for (const MixerChange& change : changes) {
        const auto taken = std::visit(
            [this, &draft](const auto& wanted) {
                return take(draft, wanted);
            },
            change);
        if (!taken) {
            return std::unexpected(taken.error());
        }
    }
    return MixerState::make(draft.parts, capabilities_)
        .transform([&state, &draft](const MixerState& next) {
            return MixerOutcome{next,
                closingFirst(std::move(draft.actions), state.parts())};
        });
}

// uses-cert: stamp GOLD FBC9-5D7B-E47A-58F0
std::expected<void, MixerRefusal> MixerRules::take(
    Draft& draft, const mixer::SetInputLevel& wanted) const
{
    const auto at = static_cast<std::size_t>(wanted.input);
    const auto checked =
        checkLevel(capabilities_.inputs[at], wanted.level);
    if (!checked) {
        return checked;
    }
    const auto level = core::TrimGain::make(wanted.level);
    const auto trim = trimOf(wanted.input, wanted.level);
    if (!level || !trim) {
        return std::unexpected(MixerRefusal::OutOfRange);
    }
    if (draft.parts.inputs[at].level == *level) {
        return {};
    }
    draft.parts.inputs[at].level = *level;
    draft.actions.emplace_back(*trim);
    return {};
}

// uses-cert: stamp GOLD 393F-68D4-F3E4-4490
std::expected<void, MixerRefusal> MixerRules::take(
    Draft& draft, const mixer::SetInputMute& wanted) const
{
    const auto at = static_cast<std::size_t>(wanted.input);
    return checkMute(capabilities_.inputs[at]).transform(
        [&draft, &wanted, at] {
            if (draft.parts.inputs[at].mute == wanted.mute) {
                return;
            }
            draft.parts.inputs[at].mute = wanted.mute;
            if (wanted.input == draft.parts.listening) {
                draft.actions.push_back(sourceMuteFor(wanted.mute));
            }
        });
}

// uses-cert: stamp GOLD 9862-BF48-FCF8-538C
std::expected<void, MixerRefusal> MixerRules::take(
    Draft& draft, const mixer::SetOutputLevel& wanted) const
{
    const auto at = static_cast<std::size_t>(wanted.output);
    const auto checked =
        checkLevel(capabilities_.outputs[at], wanted.level);
    if (!checked) {
        return checked;
    }
    // Only the speaker has a command for its level.
    if (wanted.output != MixerOutput::BtSpeaker) {
        return std::unexpected(MixerRefusal::FixedLevel);
    }
    const auto level = core::VolumeLevel::make(wanted.level);
    if (!level) {
        return std::unexpected(MixerRefusal::OutOfRange);
    }
    if (draft.parts.outputs[at].level == *level) {
        return {};
    }
    draft.parts.outputs[at].level = *level;
    draft.actions.emplace_back(SetVolumeDb{decibelsOf(wanted.level)});
    return {};
}

// uses-cert: stamp GOLD 1153-F227-417B-54E0
std::expected<void, MixerRefusal> MixerRules::take(
    Draft& draft, const mixer::SetOutputMute& wanted) const
{
    const auto at = static_cast<std::size_t>(wanted.output);
    const auto checked = checkMute(capabilities_.outputs[at]);
    if (!checked) {
        return checked;
    }
    // Only the speaker has a command for its mute.
    if (wanted.output != MixerOutput::BtSpeaker) {
        return std::unexpected(MixerRefusal::NoMute);
    }
    if (draft.parts.outputs[at].mute == wanted.mute) {
        return {};
    }
    draft.parts.outputs[at].mute = wanted.mute;
    draft.actions.emplace_back(SetOutputMute{wanted.mute});
    return {};
}

// uses-cert: stamp GOLD 7F4B-95BB-B6B6-1445
MixerOutcome afterListenedChanged(const MixerState& state, MixerInput now)
{
    return {state.listeningTo(now),
            {sourceMuteFor(state.input(now).mute)}};
}

}  // namespace dsp
