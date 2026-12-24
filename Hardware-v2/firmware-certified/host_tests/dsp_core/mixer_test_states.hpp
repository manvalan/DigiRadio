// uses-cert: stamp-file GOLD BB34-2BE7-F4AC-CC13
/// @file
/// A state of the mixer shared by its tests.
#pragma once

#include "dsp/mixer_capabilities_constants.hpp"
#include "dsp/mixer_state.hpp"
#include "mixer_test_constants.hpp"

namespace dsp::test {

/// Parts valid for program v5.1: nothing muted, the radio listened.
// uses-cert: stamp GOLD 5982-3C5F-AD5D-0962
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
// uses-cert: stamp GOLD B741-B564-9512-4A13
inline MixerState usualState()
{
    return MixerState::make(usualParts(), kProgramV51Mixer).value();
}

}  // namespace dsp::test
