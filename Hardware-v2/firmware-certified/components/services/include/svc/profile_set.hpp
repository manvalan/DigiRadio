// uses-cert: stamp-file GOLD DA5B-2C80-BAB2-8E0A
/// @file
/// The profiles of all the sources that have one.
#pragma once

#include <array>

#include "core/sound_profile.hpp"
#include "svc/profiled_source.hpp"

namespace svc {

/// One profile per source.
// uses-cert: stamp GOLD A5E4-E4E7-8610-1AD2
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

    // uses-cert: stamp GOLD 5777-FE42-D13A-1740
    explicit ProfileSet(const Profiles& profiles) : profiles_(profiles) {}

    Profiles profiles_;
};

}  // namespace svc
