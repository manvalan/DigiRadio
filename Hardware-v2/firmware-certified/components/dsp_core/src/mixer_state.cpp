// uses-cert: stamp-file GOLD 60A0-9CDD-2015-9CD6
/// @file
/// The checks of a state of the mixer.

#include "dsp/mixer_state.hpp"

#include <cstddef>

namespace dsp {

namespace {

/// Whether a strip of that capability can be so.
// uses-cert: stamp GOLD 49E7-F808-4F6F-A68A
std::expected<void, MixerRefusal> checkStrip(
    const StripCapability& capability, core::Level<core::ddB> level,
    MuteState mute)
{
    const LevelSpan& span = capability.span;
    if (level < span.lowest || span.highest < level) {
        return std::unexpected(MixerRefusal::OutOfRange);
    }
    if (mute == MuteState::Muted && capability.mute == MuteKind::Unavailable) {
        return std::unexpected(MixerRefusal::NoMute);
    }
    return {};
}

/// Checks each strip against the capability of its place.
template <typename Strip>
// uses-cert: stamp GOLD D89C-F9E1-49AA-3FAA
std::expected<void, MixerRefusal> checkStrips(
    const std::array<Strip, kMixerStripCount>& strips,
    const std::array<StripCapability, kMixerStripCount>& capabilities)
{
    for (std::size_t at = 0; at < kMixerStripCount; ++at) {
        const auto checked = checkStrip(
            capabilities[at], strips[at].level.value(), strips[at].mute);
        if (!checked) {
            return checked;
        }
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD A57B-DDFC-DFE0-DF29
std::expected<MixerState, MixerRefusal> MixerState::make(
    const MixerStateParts& parts, const MixerCapabilities& capabilities)
{
    return checkStrips(parts.inputs, capabilities.inputs)
        .and_then([&parts, &capabilities] {
            return checkStrips(parts.outputs, capabilities.outputs);
        })
        .transform([&parts] { return MixerState{parts}; });
}

// uses-cert: stamp GOLD 9A9E-DFF5-EFDD-5776
const InputStrip& MixerState::input(MixerInput input) const
{
    return parts_.inputs[static_cast<std::size_t>(input)];
}

// uses-cert: stamp GOLD 9DB3-65B3-18E5-EA37
const OutputStrip& MixerState::output(MixerOutput output) const
{
    return parts_.outputs[static_cast<std::size_t>(output)];
}

// uses-cert: stamp GOLD 0E9E-2943-9447-8223
MixerState MixerState::listeningTo(MixerInput input) const
{
    MixerStateParts parts = parts_;
    parts.listening = input;
    return MixerState{parts};
}

}  // namespace dsp
