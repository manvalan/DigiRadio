// uses-cert: stamp-file GOLD 9AC0-0628-6671-47D5
/// @file
/// The strips the listener moved without saving them as a scene. Pure
/// values.
#pragma once

#include "dsp/mix_scene.hpp"

namespace dsp {

/// A scene without a name, holding only what is its own: no mute, the
/// speaker at unity (its level is the volume) and the optical output off
/// (its power belongs to the active state).
// uses-cert: stamp GOLD 9543-8D6D-685C-E8EF
class CustomScene {
public:
    /// What of the playing strips is kept.
    [[nodiscard]] static CustomScene of(const mixer::MixScene& playing);

    /// The strips, as a scene that can be played.
    // uses-cert: stamp GOLD 3772-6833-DFD3-973C
    [[nodiscard]] const mixer::MixScene& scene() const { return scene_; }

    /// Same strips.
    [[nodiscard]] bool operator==(const CustomScene&) const = default;

private:
    // uses-cert: stamp GOLD 2B89-5AA1-BD9A-D526
    explicit CustomScene(const mixer::MixScene& scene) : scene_(scene) {}

    mixer::MixScene scene_;
};

}  // namespace dsp
