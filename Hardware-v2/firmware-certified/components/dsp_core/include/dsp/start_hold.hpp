// uses-cert: stamp-file GOLD EE22-48E7-30DA-42C6
/// @file
/// Why the start holds the stored sound back.
#pragma once

#include <variant>

#include "dsp/mixer_types.hpp"

namespace dsp {

/// The start refused the stored scene, and no input is to blame.
// uses-cert: stamp GOLD 432E-3EBA-3709-0DFA
struct SceneRefused {
    /// Same refusal.
    [[nodiscard]] bool operator==(const SceneRefused&) const = default;
};

/// The stored input that may not be used, or the refusal of the whole scene.
using StartHold = std::variant<MixerInput, SceneRefused>;

}  // namespace dsp
