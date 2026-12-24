// uses-cert: stamp-file GOLD EE4D-CD6C-1CB3-3F2C
/// @file
/// The profiles of all the sources.

#include "svc/profile_set.hpp"

#include <cstddef>

namespace svc {

// uses-cert: stamp GOLD 04DB-F667-F61F-2D42
ProfileSet ProfileSet::factory()
{
    const core::SoundProfile plain = core::SoundProfile::factory();
    return ProfileSet({plain, plain, plain, plain});
}

// uses-cert: stamp GOLD D945-7E13-659C-FAE8
core::SoundProfile ProfileSet::of(ProfiledSource source) const
{
    return profiles_[static_cast<std::size_t>(source)];
}

// uses-cert: stamp GOLD 5078-B445-7B5D-CC88
ProfileSet ProfileSet::with(ProfiledSource source,
                            const core::SoundProfile& profile) const
{
    Profiles profiles = profiles_;
    profiles[static_cast<std::size_t>(source)] = profile;
    return ProfileSet(profiles);
}

}  // namespace svc
