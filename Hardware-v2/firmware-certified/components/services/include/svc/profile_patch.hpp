// uses-cert: stamp-file GOLD 1C87-96E0-1D78-D9A1
/// @file
/// The fields of a profile someone wants to change.
#pragma once

#include <array>
#include <expected>
#include <optional>

#include "core/sound_profile.hpp"

namespace svc {

/// Only the fields present are changed; the others keep their value.
// uses-cert: stamp GOLD F58C-CB0A-DD4B-336B
struct ProfilePatch {
    /// The stages to replace.
    std::array<std::optional<core::EqStage>, core::kEqStageCount> stages{};
    /// The level of the source.
    std::optional<core::TrimGain> level{};
    /// The loudness.
    std::optional<core::LoudnessMode> loudness{};
    /// The bass enhancer.
    std::optional<core::BassEnhancer> bass{};
};

/// The profile with the patch, or why it is refused.
[[nodiscard]] std::expected<core::SoundProfile, core::ProfileError> patched(
    const core::SoundProfile& profile, const ProfilePatch& patch);

}  // namespace svc
