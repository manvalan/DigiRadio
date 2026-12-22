// uses-cert: stamp-file GOLD BCF5-82C7-E517-B3C3
/// @file
/// A sound profile that differs from the program, shared by the tests that
/// write one.
#pragma once

#include "core/sound_profile.hpp"
#include "dsp_ports_test_constants.hpp"

namespace dsp_ports::test {

/// A profile with a band in one stage, softer than the calibration.
// uses-cert: stamp GOLD 7A0A-EAA8-CBCD-24F8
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
