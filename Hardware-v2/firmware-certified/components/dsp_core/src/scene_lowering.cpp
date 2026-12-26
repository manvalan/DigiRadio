// uses-cert: stamp-file GOLD 7E97-A98B-93B6-A62C
/// @file
/// Which changes pass a held sound.

#include "dsp/scene_lowering.hpp"

#include <algorithm>
#include <variant>

namespace dsp::mixer::scene {

namespace {

/// Answers for one change over the scene that plays.
// uses-cert: stamp GOLD 4489-9D90-DF99-6D23
struct Lowers {
    /// The scene that plays, null when unknown.
    const MixScene* playing;

    /// A mute closes; lifting one opens.
    // uses-cert: stamp GOLD D42F-6FAC-C5A7-98DE
    bool operator()(const SetInputMute& wanted) const
    {
        return wanted.mute == MuteState::Muted;
    }

    /// A mute closes; lifting one opens.
    // uses-cert: stamp GOLD 6EEF-E968-EE0D-CDC2
    bool operator()(const SetOutputMute& wanted) const
    {
        return wanted.mute == MuteState::Muted;
    }

    /// Off closes; on opens.
    // uses-cert: stamp GOLD A11A-C432-97F5-D804
    bool operator()(const SetOutputPower& wanted) const
    {
        return wanted.power == OutputPower::Off;
    }

    /// An input passes only below the gain it has.
    // uses-cert: stamp GOLD 1562-241F-1758-6BFA
    bool operator()(const SetInputLevel& wanted) const
    {
        return playing != nullptr
            && wanted.level < playing->input(wanted.input).level;
    }

    /// An output passes only below the gain it has.
    // uses-cert: stamp GOLD 15C3-8D03-E090-6E83
    bool operator()(const SetOutputLevel& wanted) const
    {
        return playing != nullptr
            && wanted.level < playing->output(wanted.output).level;
    }

    /// A new routing may bring up a louder channel.
    // uses-cert: stamp GOLD ED2C-F716-8836-9BC4
    bool operator()(const SetOutputRouting& /*wanted*/) const
    {
        return false;
    }
};

}  // namespace

// uses-cert: stamp GOLD 2588-CBD2-5135-C5AB
bool onlyLowers(
    std::span<const SceneChange> changes, const MixScene* playing)
{
    return std::ranges::all_of(changes, [playing](const SceneChange& one) {
        return std::visit(Lowers{playing}, one);
    });
}

}  // namespace dsp::mixer::scene
