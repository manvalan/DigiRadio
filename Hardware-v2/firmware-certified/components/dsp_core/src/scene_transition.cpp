// uses-cert: stamp-file GOLD 1382-846B-1148-56BC
/// @file
/// The rules of a change of scene, one helper each.

#include "dsp/scene_transition.hpp"

#include <array>

namespace dsp::mixer::scene {

namespace {

constexpr std::array kInputs{MixerInput::Radio, MixerInput::Bluetooth,
                             MixerInput::Esp32};
constexpr std::array kOutputs{MixerOutput::BtSpeaker, MixerOutput::Toslink,
                              MixerOutput::Esp32};

using Steps = std::vector<SceneStep>;

/// The headroom before and after, and when to write the new one.
// uses-cert: stamp GOLD 119F-1BD8-F6CD-CC7D
struct HeadroomMove {
    Headroom next;
    HeadroomOrder order;
};

/// What the room for the two scenes asks.
// uses-cert: stamp GOLD 9FED-86B9-D363-3010
HeadroomMove headroomMove(
    const MixScene& from, const MixScene& to, EqBoost boost)
{
    const Headroom next = headroomFor(to.openInputs(), boost);
    return {next,
            headroomOrder(headroomFor(from.openInputs(), boost), next)};
}

/// Writes the headroom if this is its moment.
// uses-cert: stamp GOLD 1E15-2361-46E2-399B
void addHeadroom(const HeadroomMove& move, HeadroomOrder now, Steps& steps)
{
    if (move.order == now) {
        steps.emplace_back(WriteHeadroom{move.next});
    }
}

/// The gain at which an input is heard.
// uses-cert: stamp GOLD 83C9-ADBA-BC10-344C
ChannelGain heard(const InputStrip& strip)
{
    return strip.mute == MuteState::Muted ? kClosedChannel : strip.level;
}

/// Writes what changed of one input: a closing mute first, an opening one
/// last.
// uses-cert: stamp GOLD 4F08-3F93-EAE5-35A1
void addInput(MixerInput input, const InputStrip& from, const InputStrip& to,
              Steps& steps)
{
    const bool muteMoves = from.mute != to.mute;
    if (muteMoves && to.mute == MuteState::Muted) {
        steps.emplace_back(WriteInputMute{input, to.mute});
    }
    if (from.level != to.level) {
        steps.emplace_back(WriteInputLevel{input, to.level});
    }
    if (muteMoves && to.mute == MuteState::Passing) {
        steps.emplace_back(WriteInputMute{input, to.mute});
    }
}

/// Whether the input is heard louder afterwards, or not.
enum class Move : std::uint8_t { NotRising, Rising };

/// How the input moves.
// uses-cert: stamp GOLD 6A37-56DA-6A5F-9DD1
Move moveOf(const InputStrip& from, const InputStrip& to)
{
    return heard(from) < heard(to) ? Move::Rising : Move::NotRising;
}

/// Writes the inputs that move that way.
// uses-cert: stamp GOLD 1BBD-3E88-C6F2-10CC
void addInputs(const MixScene& from, const MixScene& to, Move wanted,
               Steps& steps)
{
    for (const MixerInput input : kInputs) {
        if (moveOf(from.input(input), to.input(input)) == wanted) {
            addInput(input, from.input(input), to.input(input), steps);
        }
    }
}

/// Whether an output is rerouted while it will be heard: it then needs its
/// own mute around the change.
// uses-cert: stamp GOLD 4FA1-5530-C81C-5A68
bool reroutedAloud(const OutputStrip& from, const OutputStrip& to)
{
    return from.routing != to.routing && to.mute == MuteState::Passing;
}

/// Mutes an output that ends muted, or that is about to be rerouted aloud.
// uses-cert: stamp GOLD B907-F70C-EF22-BDB8
void addOutputClose(MixerOutput output, const OutputStrip& from,
                    const OutputStrip& to, Steps& steps)
{
    const bool closes =
        from.mute != to.mute && to.mute == MuteState::Muted;
    if (closes || reroutedAloud(from, to)) {
        steps.emplace_back(WriteOutputMute{output, MuteState::Muted});
    }
}

/// Writes the level and the routing that changed.
// uses-cert: stamp GOLD F020-F348-BD36-DA21
void addOutputShape(MixerOutput output, const OutputStrip& from,
                    const OutputStrip& to, Steps& steps)
{
    if (from.level != to.level) {
        steps.emplace_back(WriteOutputLevel{output, to.level});
    }
    if (from.routing != to.routing) {
        steps.emplace_back(WriteOutputRouting{output, crossOf(to.routing)});
    }
}

/// Opens an output that ends heard, if it was muted or has just been.
// uses-cert: stamp GOLD C1CF-2ED1-F0A0-FFA1
void addOutputOpen(MixerOutput output, const OutputStrip& from,
                   const OutputStrip& to, Steps& steps)
{
    const bool opens =
        from.mute != to.mute && to.mute == MuteState::Passing;
    if (opens || reroutedAloud(from, to)) {
        steps.emplace_back(WriteOutputMute{output, MuteState::Passing});
    }
}

/// Writes what changed of one output.
// uses-cert: stamp GOLD B0E0-3A0F-D6CC-DBB9
void addOutput(MixerOutput output, const OutputStrip& from,
               const OutputStrip& to, Steps& steps)
{
    addOutputClose(output, from, to, steps);
    addOutputShape(output, from, to, steps);
    addOutputOpen(output, from, to, steps);
}

/// Writes every output.
// uses-cert: stamp GOLD 1C14-5530-80E2-FC99
void addOutputs(const MixScene& from, const MixScene& to, Steps& steps)
{
    for (const MixerOutput output : kOutputs) {
        addOutput(output, from.output(output), to.output(output), steps);
    }
}

}  // namespace

// uses-cert: stamp GOLD 4EC8-D5B1-4CF5-7DB9
std::vector<SceneStep> transition(
    const MixScene& from, const MixScene& to, EqBoost boost)
{
    Steps steps;
    const HeadroomMove room = headroomMove(from, to, boost);
    addHeadroom(room, HeadroomOrder::BeforeStrips, steps);
    addInputs(from, to, Move::NotRising, steps);
    addInputs(from, to, Move::Rising, steps);
    addOutputs(from, to, steps);
    addHeadroom(room, HeadroomOrder::AfterStrips, steps);
    return steps;
}

}  // namespace dsp::mixer::scene
