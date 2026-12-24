// uses-cert: stamp-file GOLD 3AA3-E9A6-DE88-6161
/// @file
/// Profiles the tests of the services share.
#pragma once

#include <variant>

#include "core/point.hpp"
#include "core/sound_profile.hpp"
#include "profile_test_constants.hpp"

namespace svc_test {

/// The stage the tests change.
// uses-cert: stamp GOLD A536-95FA-3E87-4285
inline core::EqStageIndex changedStage()
{
    return core::EqStageIndex::make(kChangedStage).value();
}

/// A band that cuts.
// uses-cert: stamp GOLD FF4D-0980-011E-2220
inline core::EqBand testBand()
{
    return {core::EqFrequency::make(kBandHz).value(),
            core::QFactor::make(kBandQ).value(),
            core::EqGain::make(kBandGain).value()};
}

/// The factory profile with a band and a lower level.
// uses-cert: stamp GOLD EFD1-A2A6-1424-2CC6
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
// uses-cert: stamp GOLD D7E5-9953-C413-B4C7
inline core::Instant<core::ms> at(core::Delay<core::ms> time)
{
    return core::Instant<core::ms>(time);
}

}  // namespace svc_test
