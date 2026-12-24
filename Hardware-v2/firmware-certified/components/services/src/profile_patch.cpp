// uses-cert: stamp-file GOLD 9674-8B01-4A15-3458
/// @file
/// A patch over a profile.

#include "svc/profile_patch.hpp"

#include <cstddef>
#include <cstdint>

namespace svc {

namespace {

using Patched = std::expected<core::SoundProfile, core::ProfileError>;

/// The profile with the stages the patch has.
// uses-cert: stamp GOLD 2CA0-23DE-2474-7B2A
Patched withStages(core::SoundProfile profile, const ProfilePatch& patch)
{
    for (std::size_t number = 0; number < patch.stages.size(); ++number) {
        if (!patch.stages[number]) {
            continue;
        }
        const auto next = profile.withStage(
            core::EqStageIndex::make(static_cast<std::uint8_t>(number))
                .value(),
            *patch.stages[number]);
        if (!next) {
            return next;
        }
        profile = *next;
    }
    return profile;
}

}  // namespace

// uses-cert: stamp GOLD 5E96-DD90-97CC-5018
Patched patched(const core::SoundProfile& profile, const ProfilePatch& patch)
{
    return withStages(profile, patch)
        .transform([&patch](const core::SoundProfile& staged) {
            return staged.withLevel(patch.level.value_or(staged.level()))
                .withLoudness(patch.loudness.value_or(staged.loudness()))
                .withBass(patch.bass.value_or(staged.bass()));
        });
}

}  // namespace svc
