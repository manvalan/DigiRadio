// uses-cert: stamp-file GOLD 0F57-3B5D-FA37-D1C9
/// @file
/// A profile with the sound the device shows, shared by the adapter tests.
#pragma once

#include "api/audio_views.hpp"
#include "dsp_ports/factory_sound.hpp"

namespace dsp_ports::test {

/// Radio at full volume with the sound of the program.
// uses-cert: stamp GOLD 1E51-C32E-1CA1-7F29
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
