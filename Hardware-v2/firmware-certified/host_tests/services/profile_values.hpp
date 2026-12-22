// uses-cert: stamp-file GOLD 006C-5FD0-B033-66B7
/// @file
/// Profiles the tests of the services share.
#pragma once

#include <variant>

#include "core/point.hpp"
#include "core/sound_profile.hpp"
#include "profile_test_constants.hpp"

namespace svc_test {

/// The stage the tests change.
// uses-cert: stamp GOLD 7691-FDBD-4E7D-8A3C
inline core::EqStageIndex changedStage()
{
    return core::EqStageIndex::make(kChangedStage).value();
}

/// A band that cuts.
// uses-cert: stamp GOLD EE8D-2C75-3E29-4FC9
inline core::EqBand testBand()
{
    return {core::EqFrequency::make(kBandHz).value(),
            core::QFactor::make(kBandQ).value(),
            core::EqGain::make(kBandGain).value()};
}

/// The factory profile with a band and a lower level.
// uses-cert: stamp GOLD 2FF5-26E2-06C8-0840
inline core::SoundProfile shapedProfile()
{
    return core::SoundProfile::factory()
        .withStage(changedStage(), testBand())
        .value()
        .withLevel(core::TrimGain::make(kDabLevel).value());
}

}  // namespace svc_test

namespace svc_test {

/// The instant at that distance from the start of the board.
// uses-cert: stamp GOLD C1BC-6D39-4805-A417
inline core::Instant<core::ms> at(core::Delay<core::ms> time)
{
    return core::Instant<core::ms>(time);
}

}  // namespace svc_test
