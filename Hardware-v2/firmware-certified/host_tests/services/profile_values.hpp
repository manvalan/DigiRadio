// uses-cert: stamp-file GOLD 8118-168A-7C87-86BC
/// @file
/// Profiles the tests of the services share.
#pragma once

#include <variant>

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
