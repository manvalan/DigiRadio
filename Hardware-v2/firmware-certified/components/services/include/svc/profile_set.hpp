// uses-cert: stamp-file GOLD 7FA9-9F1F-0960-E7C2
/// @file
/// The profiles of all the sources that have one.
#pragma once

#include <array>

#include "core/sound_profile.hpp"
#include "svc/profiled_source.hpp"

namespace svc {

/// One profile per source.
// uses-cert: stamp GOLD BFB4-27FE-9563-F7B1
class ProfileSet {
public:
    /// Every source sounds like the program alone.
    [[nodiscard]] static ProfileSet factory();

    /// The profile of the source.
    [[nodiscard]] core::SoundProfile of(ProfiledSource source) const;

    /// These profiles with another one for that source.
    [[nodiscard]] ProfileSet with(ProfiledSource source,
                                  const core::SoundProfile& profile) const;

    /// Same profiles.
    [[nodiscard]] bool operator==(const ProfileSet&) const = default;

private:
    using Profiles =
        std::array<core::SoundProfile, kProfiledSources.size()>;

    // uses-cert: stamp GOLD 23B4-528E-3B3E-D325
    explicit ProfileSet(const Profiles& profiles) : profiles_(profiles) {}

    Profiles profiles_;
};

}  // namespace svc
