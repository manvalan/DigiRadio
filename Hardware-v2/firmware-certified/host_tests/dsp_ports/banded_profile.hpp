// uses-cert: stamp-file GOLD AE08-1D6F-DFFA-6B87
/// @file
/// A sound profile that differs from the program, shared by the tests that
/// write one.
#pragma once

#include "core/sound_profile.hpp"
#include "dsp_ports_test_constants.hpp"

namespace dsp_ports::test {

/// A profile with a band in one stage, softer than the calibration.
// uses-cert: stamp GOLD 23EA-1FA5-451C-0DAE
inline core::SoundProfile bandedProfile()
{
    const core::EqBand band{
        core::EqFrequency::make(kProfileHz).value(),
        core::QFactor::make(kProfileQ).value(),
        core::EqGain::make(kProfileGain).value()};
    return core::SoundProfile::factory()
        .withLevel(core::TrimGain::make(kSourceLevel).value())
        .withStage(
            core::EqStageIndex::make(kProfileBandStage).value(), band)
        .value();
}

}  // namespace dsp_ports::test
