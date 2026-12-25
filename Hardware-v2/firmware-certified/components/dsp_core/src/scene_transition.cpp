// uses-cert: stamp-file GOLD 6EFA-8DAF-3617-BF8A
/// @file
/// The rules of a change of scene, one helper each.

#include "dsp/scene_transition.hpp"

#include <array>

namespace dsp::mixer::scene {

namespace {

constexpr std::array kInputs{MixerInput::Radio, MixerInput::Bluetooth,
                             MixerInput::Esp32};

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

}  // namespace

// uses-cert: stamp GOLD 4BF0-AB87-7044-936D
std::vector<SceneStep> transition(
    const MixScene& from, const MixScene& to, EqBoost boost)
{
    Steps steps;
    const HeadroomMove room = headroomMove(from, to, boost);
    addHeadroom(room, HeadroomOrder::BeforeStrips, steps);
    addInputs(from, to, Move::NotRising, steps);
    addInputs(from, to, Move::Rising, steps);
    addHeadroom(room, HeadroomOrder::AfterStrips, steps);
    return steps;
}

}  // namespace dsp::mixer::scene
