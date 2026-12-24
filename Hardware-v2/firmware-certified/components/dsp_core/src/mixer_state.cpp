// uses-cert: stamp-file GOLD 7B65-BEC9-F65A-CB5C
/// @file
/// The checks of a state of the mixer.

#include "dsp/mixer_state.hpp"

#include <cstddef>

namespace dsp {

namespace {

/// Whether a strip of that capability can be so.
// uses-cert: stamp GOLD C4C6-3D07-B9EB-E400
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
// uses-cert: stamp GOLD ACDF-3DC9-4F05-AFAD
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

// uses-cert: stamp GOLD 7C4E-B05D-B29A-50F4
std::expected<MixerState, MixerRefusal> MixerState::make(
    const MixerStateParts& parts, const MixerCapabilities& capabilities)
{
    return checkStrips(parts.inputs, capabilities.inputs)
        .and_then([&parts, &capabilities] {
            return checkStrips(parts.outputs, capabilities.outputs);
        })
        .transform([&parts] { return MixerState{parts}; });
}

// uses-cert: stamp GOLD 0A93-39E4-B714-3E35
const InputStrip& MixerState::input(MixerInput input) const
{
    return parts_.inputs[static_cast<std::size_t>(input)];
}

// uses-cert: stamp GOLD CA37-C887-221B-EE5B
const OutputStrip& MixerState::output(MixerOutput output) const
{
    return parts_.outputs[static_cast<std::size_t>(output)];
}

// uses-cert: stamp GOLD 4117-11DD-35F6-856D
MixerState MixerState::listeningTo(MixerInput input) const
{
    MixerStateParts parts = parts_;
    parts.listening = input;
    return MixerState{parts};
}

}  // namespace dsp
