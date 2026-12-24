// uses-cert: stamp-file GOLD 8AD6-83E2-DD36-3202
/// @file
/// A state of the mixer shared by its tests.
#pragma once

#include "dsp/mixer_capabilities_constants.hpp"
#include "dsp/mixer_state.hpp"
#include "mixer_test_constants.hpp"

namespace dsp::test {

/// Parts valid for program v5.1: nothing muted, the radio listened.
// uses-cert: stamp GOLD 6D2A-83E5-6F4D-123C
inline MixerStateParts usualParts()
{
    const auto trim = [](core::Level<core::ddB> level) {
        return InputStrip{
            core::TrimGain::make(level).value(), MuteState::Passing};
    };
    const auto out = [](core::Level<core::ddB> level) {
        return OutputStrip{
            core::VolumeLevel::make(level).value(), MuteState::Passing};
    };
    return {{trim(kRadioTrim), trim(kBluetoothTrim), trim(kEsp32Trim)},
            {out(kSpeakerLevel), out(kLineLevel), out(kLineLevel)},
            MixerInput::Radio};
}

/// The state made of the usual parts.
// uses-cert: stamp GOLD 2BB2-F0C5-F9E8-A20F
inline MixerState usualState()
{
    return MixerState::make(usualParts(), kProgramV51Mixer).value();
}

}  // namespace dsp::test
