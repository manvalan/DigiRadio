// uses-cert: stamp-file GOLD 269E-72FE-E72F-894A
/// @file
/// The profiles of all the sources.

#include "svc/profile_set.hpp"

#include <cstddef>

namespace svc {

// uses-cert: stamp GOLD 2CF1-2C53-2899-E02E
ProfileSet ProfileSet::factory()
{
    const core::SoundProfile plain = core::SoundProfile::factory();
    return ProfileSet({plain, plain, plain, plain});
}

// uses-cert: stamp GOLD A15D-9777-B6FC-3CBC
core::SoundProfile ProfileSet::of(ProfiledSource source) const
{
    return profiles_[static_cast<std::size_t>(source)];
}

// uses-cert: stamp GOLD A4FA-B55F-E740-8B3E
ProfileSet ProfileSet::with(ProfiledSource source,
                            const core::SoundProfile& profile) const
{
    Profiles profiles = profiles_;
    profiles[static_cast<std::size_t>(source)] = profile;
    return ProfileSet(profiles);
}

}  // namespace svc
