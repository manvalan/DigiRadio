// uses-cert: stamp-file GOLD F5A5-CF98-7D20-8322
/// @file
/// A profile with the sound the device shows, shared by the adapter tests.
#pragma once

#include "api/audio_views.hpp"
#include "dsp_ports/factory_sound.hpp"

namespace dsp_ports::test {

/// Radio at full volume with the sound of the program.
// uses-cert: stamp GOLD 6F15-BDC2-AFC6-C7D3
inline api::AudioProfileView shownProfile()
{
    FactorySound factory;
    const SoundView sound = *factory.current();
    api::AudioProfileView profile;
    profile.eq = sound.eq;
    profile.enhancements = sound.enhancements;
    return profile;
}

}  // namespace dsp_ports::test
