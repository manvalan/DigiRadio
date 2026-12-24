// uses-cert: stamp-file GOLD 0F1A-62CF-C88F-02F9
/// @file
/// The rules of the mixer.

#include "dsp/mixer_rules.hpp"

#include <cstddef>

#include "dsp/mixer_inputs.hpp"

namespace dsp {

namespace {

/// Whether a strip of that capability can move to the level.
// uses-cert: stamp GOLD E01A-68C5-0C2C-BACA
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
// uses-cert: stamp GOLD 96FB-2860-0199-2305
std::expected<void, MixerRefusal> checkMute(const StripCapability& capability)
{
    if (capability.mute == MuteKind::Unavailable) {
        return std::unexpected(MixerRefusal::NoMute);
    }
    return {};
}

/// The level in dB, the unit of the commands.
// uses-cert: stamp GOLD 408A-633F-8088-56FE
double decibelsOf(core::Level<core::ddB> level)
{
    using Tenth = core::ddB::Scale;
    return static_cast<double>(level.value() * Tenth::num) / Tenth::den;
}

/// The trim command of an input at a level.
// uses-cert: stamp GOLD B29B-4BE8-6DB9-EA77
std::expected<SetSourceTrim, MixerRefusal> trimOf(
    MixerInput input, core::Level<core::ddB> level)
{
    const auto gain = TrimGain::make(decibelsOf(level));
    if (!gain) {
        return std::unexpected(MixerRefusal::OutOfRange);
    }
    return SetSourceTrim{trimInputOf(input), *gain};
}

/// The source mute as that state of the listened input wants it.
// uses-cert: stamp GOLD C335-4F43-BD64-38DD
MixerAction sourceMuteFor(MuteState mute)
{
    if (mute == MuteState::Muted) {
        return Mute{};
    }
    return Unmute{};
}

}  // namespace

// uses-cert: stamp GOLD CDA3-A87B-0320-3A8C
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
        .transform([&draft](const MixerState& next) {
            return MixerOutcome{next, std::move(draft.actions)};
        });
}

// uses-cert: stamp GOLD 3B5D-15DD-7484-1F44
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
    draft.parts.inputs[at].level = *level;
    draft.actions.emplace_back(*trim);
    return {};
}

// uses-cert: stamp GOLD 5152-8419-E4FC-BFF1
std::expected<void, MixerRefusal> MixerRules::take(
    Draft& draft, const mixer::SetInputMute& wanted) const
{
    const auto at = static_cast<std::size_t>(wanted.input);
    return checkMute(capabilities_.inputs[at]).transform(
        [&draft, &wanted, at] {
            draft.parts.inputs[at].mute = wanted.mute;
            if (wanted.input == draft.parts.listening) {
                draft.actions.push_back(sourceMuteFor(wanted.mute));
            }
        });
}

// uses-cert: stamp GOLD 0E89-2F12-D973-4D76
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
    draft.parts.outputs[at].level = *level;
    draft.actions.emplace_back(SetVolumeDb{decibelsOf(wanted.level)});
    return {};
}

// uses-cert: stamp GOLD A63D-BA75-CE3C-FB9A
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
    draft.parts.outputs[at].mute = wanted.mute;
    draft.actions.emplace_back(SetOutputMute{wanted.mute});
    return {};
}

// uses-cert: stamp GOLD AA88-518A-364E-5843
MixerOutcome afterListenedChanged(const MixerState& state, MixerInput now)
{
    return {state.listeningTo(now),
            {sourceMuteFor(state.input(now).mute)}};
}

}  // namespace dsp
